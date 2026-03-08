#define _GNU_SOURCE
#include "multithreaded.h"
#include <dirent.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

int t0_r = 0;
int t0_w = 0;
int t1_r = 0;
int t1_w = 0;
int nthread;
char *dir_struct;
pthread_mutex_t t0_lk = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t t1_lk = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t t0_act_t_lk = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t output_lk = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t t0_has_content = PTHREAD_COND_INITIALIZER;
int t0_act_thread = 0;
static char *t0[1000];
static FileLink *t1[1000];

int quit_filesearch = 0;

void free_fl(FileLink *fl) {
  for (int i = 0; i < fl->in_w; i++) {
    free(fl->inlink[i]);
  }

  for (int i = 0; i < fl->out_w; i++) {
    free(fl->outlink[i]);
  }

  free(fl);
}

// taken from:
// https://stackoverflow.com/questions/25767841/how-do-i-concatenate-the-string-elements-of-my-array-into-a-single-string-in-c
char *strjoinarray(char *dest, char *strings[], size_t number, char *glue) {
  size_t glue_length = strlen(glue);

  char *target = dest; // where to copy the next elements
  *target = '\0';
  for (size_t i = 0; i < number; i++) {
    if (i > 0) { // need glue
      strcat(target, glue);
      target += glue_length;
    }
    strcat(target, strings[i]);
    target += strlen(strings[i]); // move to the end
  };
  return dest;
}

/*
  Used for traversing the directories and creating the FileLink structs.

  @param name
  The name of the directory

  @param thread_id
  Integer thread ID
*/
void traverse_dir(char *name, int thread_id) {
  DIR *dir;
  struct dirent *dp;

  // handle failing to open
  if (!(dir = opendir(name))) {
    perror("opendir");
    return;
  }

  // read through file
  while ((dp = readdir(dir)) != NULL) {
    // handle subdirectories by adding them to t0
    if (dp->d_type == DT_DIR) {
      char path[1024];

      if (strcmp(dp->d_name, ".") && strcmp(dp->d_name, "..")) {
        snprintf(path, sizeof(path), "%s/%s", name, dp->d_name);

        printf("[%d] T-0 ENQUEUE %s\n", thread_id, path);

        pthread_mutex_lock(&t0_lk);
        t0[t0_w++] = strdup(path);
        pthread_mutex_unlock(&t0_lk);

        pthread_cond_signal(&t0_has_content);
      }
      // handle files by creating a FileLink struct for them
    } else {
      char path[1024];
      snprintf(path, sizeof(path), "%s/%s", name, dp->d_name);

      printf("[%d] T-0 FILE %s\n", thread_id, path);

      FileLink *fl = malloc(sizeof(FileLink));

      strcpy(fl->path, path);
      strcpy(fl->name, dp->d_name);
      fl->in_w = fl->in_r = fl->out_w = fl->out_r = 0;

      pthread_mutex_lock(&t1_lk);
      t1[t1_w++] = fl;
      pthread_mutex_unlock(&t1_lk);
    }
  };

  closedir(dir);
}

/*
  This is the function that threads in Task Queue 0 run.

  @param arg
  The thread ID (`i` in the for loop).
  This thread ID must be 0 to N - 1 according to the specs.
*/
void *t0_thread(void *arg) {
  for (;;) {
    pthread_mutex_lock(&t0_lk);
    // queue is not empty
    if (t0_w != t0_r) {
      // "dequeue" the task from Task Queue 0
      // This is done by incrementing the t0_r which
      // means we won't be able to reference previous tasks
      char *name = t0[t0_r++];
      pthread_mutex_unlock(&t0_lk);

      // This output is required by the docs! DO NOT DELETE THIS
      printf("[%d] T-0 DIR %s\n", *((int *)arg), name);

      // call helper function to traverse
      traverse_dir(name, *((int *)arg));
    } else { // queue is empty
      pthread_mutex_unlock(&t0_lk);
      pthread_mutex_lock(&t0_act_t_lk);
      if (t0_act_thread > 1) {
        t0_act_thread--; // decrement active threads
        pthread_cond_wait(&t0_has_content,
                          &t0_act_t_lk); // wait for more content
      } else {
        // the last active thread reaches here
        // assume there are no more files left since no content has been added
        quit_filesearch = 1;
        pthread_cond_broadcast(&t0_has_content); // wake up other threads
      }
      pthread_mutex_unlock(&t0_act_t_lk);

      // terminate thread if done looking for files
      if (quit_filesearch)
        pthread_exit(0);
      else {
        pthread_mutex_lock(&t0_act_t_lk);
        t0_act_thread++;
        pthread_mutex_unlock(&t0_act_t_lk);
      }
    }
  }
}

/*
  Recursively search through directories given a starting
  point / directory for inlinks (mentions) of a given file.

  @param fl
  The file which we want to look out for

  @param dir_path
  The starting point / directory

  @param thread_id
  Thread ID for printing
*/
void search_inlink(FileLink *fl, char *dir_path, int thread_id) {
  DIR *dir = opendir(dir_path);

  // This is required in the specs. DO NOT DELETE!!
  printf("[%d] T-1 DIR %s %s\n", thread_id, fl->name, dir_path);
  struct dirent *dp;

  while ((dp = readdir(dir)) != NULL) {
    // handle directories
    if (dp->d_type == DT_DIR) {
      if (strcmp(dp->d_name, ".") && strcmp(dp->d_name, "..")) {
        char path[1024];
        snprintf(path, sizeof(path), "%s/%s", dir_path, dp->d_name);
        search_inlink(fl, path,
                      thread_id); // recursively look through directories
      }

      // handle regular files
    } else {
      if (strcmp(dp->d_name, fl->name)) {
        char cmd[1024];

        // use grep to look for mentions of the file
        snprintf(cmd, sizeof(cmd), "grep %s %s/%s > /dev/null", fl->name,
                 dir_path, dp->d_name);

        int return_code = system(cmd);

        if (return_code == 0) {
          fl->inlink[fl->in_w++] = strdup(dp->d_name);
          // This is required in the specs. DO NOT DELETE!!
          printf("[%d] T-1 INLINK %s %s\n", thread_id, fl->name, dp->d_name);
        } else {
          // This is required in the specs. DO NOT DELETE!!
          printf("[%d] T-1 NO-INLINK %s %s\n", thread_id, fl->name, dp->d_name);
        }
      }
    }
  }
  closedir(dir);
}

/*
  Perform grep on the current file to find all links to other files.
  We iterate through all known filenames in t1 (Task Queue 1).

  @param fl
  The current file which we will be looking through.
*/
void search_outlink(FileLink *fl, int thread_id) {
  int ctr = 0;
  // iterating through t1
  FileLink *fl2 = t1[ctr++];

  while (fl2 != NULL) {
    if (strcmp(fl->name, fl2->name)) {

      char cmd[1024];

      // using grep to check for mentions of this file
      snprintf(cmd, sizeof(cmd), "grep %s %s > /dev/null", fl2->name, fl->path);

      int return_code = system(cmd);

      // if we successfully find an outlink we add it to the FileLink struct of
      // fl
      if (return_code == 0) {
        fl->outlink[fl->out_w++] = strdup(fl2->name);
      }
    }
    fl2 = t1[ctr++];
  }

  // This is required in the specs. DO NOT DELETE!!
  printf("[%d] T-1 %s %d\n", thread_id, fl->name, fl->out_w);
}

/*
  This is the function called by threads in Task Queue 1.

  @param args
  This is a `t1_inputs *` which contains the int pointer `output` (file
  descriptor) and the integer `thread_id`.
*/
void *t1_thread(void *args) {

  int *output = (int *)((t1_inputs *)args)->output;
  int thread_id = (int)((t1_inputs *)args)->thread_id;

  FileLink *fl;

  if (*output == -1) {
    perror("open");
    pthread_exit(NULL);
  }
  while (1) {
    pthread_mutex_lock(&t1_lk);

    // if Task Queue 1 is empty, stop
    // (there shouldn't be any more coming in since t0 is done)
    if (t1_r == t1_w) {
      pthread_mutex_unlock(&t1_lk);
      break;
    }

    // "dequeue" and move the read index
    fl = t1[t1_r++];

    pthread_mutex_unlock(&t1_lk);

    printf("[%d] T-1 START %s\n", thread_id, fl->name);

    // get inlink and outlink
    search_inlink(fl, "files", thread_id);
    search_outlink(fl, thread_id);

    // preparing the entry
    char entry[1024];
    char outlink_str[4096];
    char inlink_str[4096];

    strjoinarray(inlink_str, fl->inlink, fl->in_w, ",");
    strjoinarray(outlink_str, fl->outlink, fl->out_w, ",");

    snprintf(entry, sizeof(entry), "%s|%s|[%s]|[%s]", fl->path, fl->name,
             inlink_str, outlink_str);

    // print for debugging
    // printf("[%d] T-1 ENTRY: %s\n", thread_id, entry);

    // writing entry to output file
    pthread_mutex_lock(&output_lk);
    write(*output, entry, strlen(entry));
    write(*output, "\n", 1);
    pthread_mutex_unlock(&output_lk);
  }

  pthread_exit(NULL);
}

int main(int argc, char *argv[]) {
  nthread = atoi(argv[1]);
  dir_struct = argv[2];

  pthread_t threads[nthread];

  t0[t0_w++] = "./files";

  int thread_ids[nthread];    // avoid dereference race
  for (int i = 0; i < nthread; i++) {
    pthread_mutex_lock(&t0_act_t_lk);
    t0_act_thread++;
    pthread_mutex_unlock(&t0_act_t_lk);

    thread_ids[i] = i;
    pthread_create(&threads[i], NULL, t0_thread, &thread_ids[i]);
  }

  for (int i = 0; i < nthread; i++) {
    pthread_join(threads[i], NULL);
  }

  char filename[1024];
  snprintf(filename, sizeof(filename), "part-1-outputs/%s_%d_file_links.txt", dir_struct,
           nthread);
           
  remove(filename);
  int output = open(filename, O_CREAT | O_RDWR, S_IRWXU);

  t1_inputs inputs[nthread];   // avoid dereference race
  for (int i = 0; i < nthread; i++) {
    inputs[i].output = &output;
    inputs[i].thread_id = i;
    //t1_inputs inputs = {&output, i}; // setting up the inputs (not sure if this
                                     // will overflow the stack sana it won't)
    pthread_create(&threads[i], NULL, t1_thread, &inputs[i]);
  }

  for (int i = 0; i < nthread; i++) {
    pthread_join(threads[i], NULL);
  }

  // cleaning up
  int ctr = 0;
  FileLink *fl2 = t1[ctr++];

  while (fl2 != NULL) {
    free_fl(fl2);
    fl2 = t1[ctr++];
  }

  close(output);

  return 0;
}
