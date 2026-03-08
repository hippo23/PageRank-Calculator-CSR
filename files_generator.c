#define _GNU_SOURCE
#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define MAX(x, y) (((x) > (y)) ? (x) : (y))

int MAX_DIRS;
int MAX_DEPTH;
int MAX_FILES;

int dir_ctr;
int file_ctr;
int *dir_level_ctr;

/*
  Utilised for file_random writing, wherein we might write
  a link to a file that already has said link. Mildly inefficient
  , but simple.

  @param fd
  The file that we are writing to.

  @param buf
  The content we are writing.

  @param nbytes
  How much bytes we are writing.

  @param path
  The path of the file we are writing to (needed for grep).
*/
void safe_write(int fd, char *buf, int nbytes, char *path) {
  printf("calling safe_write, %s, %s\n", buf, path);
  char cmd[1024];
  snprintf(cmd, sizeof(cmd), "grep %s %s > /dev/null", buf, path);

  printf("%s%s", buf, path);
  int return_code = system(cmd);

  printf("grep call ended\n");

  if (return_code == 256) {
    write(fd, buf, nbytes);
    write(fd, "\n", 1);
  }

  printf("returning from safe_write\n");
}

/*
  Used for populating a directory with files and sub-directories.

  @param depth
  Used to know if we should end recursion.

  @param path
  The path is used for opening and closing the directory we are
  currently in.
*/
void fill_directory(int depth, char *path) {
  // printf("filling directory: %s\n", path);

  int dirs = rand() % MAX_DIRS;
  int files = rand() % MAX_FILES;

  if (depth == 0)
    return;

  for (int i = 0; i < dirs; i++) {
    char name[2048];
    snprintf(name, sizeof(name), "%s/dir_%03d", path, dir_ctr++);
    mkdir(name, S_IRWXU);
    fill_directory(depth - 1, name);
  }

  for (int i = 0; i < files; i++) {
    char name[2048];
    snprintf(name, sizeof(name), "%s/file_%03d.txt", path, file_ctr);
    int fd = open(name, O_CREAT | O_TRUNC | O_RDWR, S_IRWXU);
    if (fd < 0)
      perror("open");
    close(fd);
    file_ctr++;
  }
}

void fill_directory_minisize(int depth, char *path) {
  // printf("filling directory: %s\n", path);

  int dirs = rand() % dir_level_ctr[depth];
  int files = rand() % MAX_FILES;

  if (depth == 0)
    return;

  for (int i = 0; i < dirs; i++) {
    char name[1024];
    snprintf(name, sizeof(name), "%s/dir_%03d", path, dir_ctr++);
    mkdir(name, S_IRWXU);
    dir_level_ctr[depth]--;
    fill_directory(depth - 1, name);
  }

  for (int i = 0; i < files; i++) {
    char name[1024];
    snprintf(name, sizeof(name), "%s/file_%03d.txt", path, file_ctr);
    int fd = open(name, O_CREAT | O_TRUNC | O_RDWR, S_IRWXU);
    if (fd < 0)
      perror("open");
    close(fd);
    file_ctr++;
  }
}

void fill_forest(char *path) {
  DIR *dir = opendir(path);
  struct dirent *dp1;
  struct dirent *dp2;

  while ((dp1 = readdir(dir)) != NULL) {
    char child[1024];
    snprintf(child, sizeof(child), "%s/%s", path, dp1->d_name);
    // if this is not a file, continue
    if (dp1->d_type == DT_DIR) {
      if (strcmp(dp1->d_name, ".") && strcmp(dp1->d_name, "..")) {
        fill_forest(child);
      }
      continue;
    }

    // printf("linking: %s\n", child);

    int fd = open(child, O_RDWR | O_APPEND);

    DIR *link_dir = opendir(path);

    int max_files = rand() % MAX_FILES;
    int ctr = 0;
    while ((dp2 = readdir(link_dir)) != NULL && ctr < max_files) {
      // for all entries that are not a file
      if (dp2->d_type == DT_DIR || strcmp(dp1->d_name, dp2->d_name) == 0)
        continue;

      char content[1024];
      snprintf(content, sizeof(content), "%s", dp2->d_name);
      // printf("->to: %s\n", dp2->d_name);

      // we write its name into dp1
      safe_write(fd, content, strlen(content), child);
      ctr++;
    }

    close(fd);
    closedir(link_dir);
  }

  closedir(dir);
}

char *fill_connected(char *dir_path, char *last_file, char **first_file,
                     int is_first) {
  DIR *dir = opendir(dir_path);
  struct dirent *dp;
  char *prev_file = last_file;

  while ((dp = readdir(dir)) != NULL) {
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", dir_path, dp->d_name);
    if (dp->d_type == DT_DIR) {
      if (strcmp(dp->d_name, ".") && strcmp(dp->d_name, "..")) {
        prev_file = fill_connected(path, prev_file, first_file, 0);
      }
    } else {
      if (*first_file == NULL) {
        // printf("assigning first file %s\n", path);
        *first_file = strdup(path);
      }

      if (prev_file) {
        // printf("linking %s to %s\n", dp->d_name, prev_file);
        char buf[100];
        strcpy(buf, prev_file);

        int fd = open(path, O_WRONLY | O_APPEND);
        write(fd, buf, strlen(buf));
        close(fd);

        free(prev_file);
      }

      prev_file = strdup(dp->d_name);
    }
  }

  closedir(dir);

  if (is_first) {
    // printf("linking first file %s to %s\n", *first_file, prev_file);
    char buf[100];
    strcpy(buf, prev_file);

    int fd = open(*first_file, O_WRONLY | O_APPEND);
    write(fd, buf, strlen(buf));
    close(fd);

    free(*first_file);
  }

  return prev_file;
}

void copy_file(char *copy_from, char *copy_to, char *name) {
  FILE *f_from = fopen(copy_from, "r");
  FILE *f_to = fopen(copy_to, "w");

  char line[1024];

  while (fgets(line, sizeof(line), f_from) != NULL) {
    strtok(line, "\n");

    if (!strcmp(line, name))
      continue;

    int bwrite = fwrite(line, sizeof(char), strlen(line), f_to);
    if (bwrite != strlen(line)) {
      perror("error writing to file.");
      fclose(f_from);
      fclose(f_to);
      return;
    }
    fwrite("\n", sizeof(char), 1, f_to);
  }

  fclose(f_from);
  fclose(f_to);
}

void copy_all(char *dir_path, char *copy_from) {
  DIR *dir = opendir(dir_path);
  struct dirent *dp;

  while ((dp = readdir(dir)) != NULL) {
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", dir_path, dp->d_name);
    if (dp->d_type == DT_DIR) {
      if (strcmp(dp->d_name, ".") && strcmp(dp->d_name, "..")) {
        copy_all(path, copy_from);
      }
    } else {
      copy_file(copy_from, path, dp->d_name);
    }
  }
  closedir(dir);
}

void fill_full(char *dir_path, int total_files) {
  char *file_names[total_files];

  FILE *tmp = fopen("temp_cpy.txt", "w+");

  for (int i = 0; i < total_files; i++) {
    char name[1024];
    snprintf(name, sizeof(name), "file_%03d.txt\n", i);
    fwrite(name, sizeof(char), strlen(name), tmp);
  }

  fclose(tmp);

  copy_all(dir_path, "temp_cpy.txt");
}

void fill_random(char *dir_path, int total_files) {
  printf("calling fill_random\n");
  DIR *dir = opendir(dir_path);
  struct dirent *dp;

  while ((dp = readdir(dir)) != NULL) {
    printf("opening %s\n", dp->d_name);
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", dir_path, dp->d_name);
    if (dp->d_type == DT_DIR) {
      if (strcmp(dp->d_name, ".") && strcmp(dp->d_name, "..")) {
        fill_random(path, total_files);
      }
    } else {
      int count_of_files = rand() % total_files;

      for (int i = 0; i < count_of_files; i++) {
        printf("creating a file\n");
        char name[1024];
        int file_num = rand() % total_files;

        snprintf(name, sizeof(name), "file_%03d.txt", file_num);

        // don't add self links
        if (!strcmp(dp->d_name, name))
          continue;

        int fd = open(path, O_WRONLY, O_APPEND);
        safe_write(fd, name, strlen(name), path);
        close(fd);
      }
    }
  }

  closedir(dir);
}

void fill_files(int mode) {
  printf("picking a mode\n");
  // 0 - forest, 1 - connected, 2 - full, 3 - random
  if (mode == 0) {
    fill_forest("files");
  } else if (mode == 1) {
    char *first_file_inner = NULL;
    char **first_file = &first_file_inner;
    char *last_file = fill_connected("files", NULL, first_file, 1);
    fill_random("files", file_ctr);
    free(last_file);
  } else if (mode == 2) {
    fill_full("files", file_ctr);
  } else {
    fill_random("files", file_ctr);
  }
}

int main(int argc, char *argv[]) {
  srand(time(NULL));
  MAX_FILES = atoi(argv[1]);
  MAX_DIRS = atoi(argv[2]);
  int depth = atoi(argv[3]);
  int mode = atoi(argv[4]);

  dir_level_ctr = malloc(sizeof(int) * depth);
  for (int i = 0; i < depth; i++) {
    dir_level_ctr[i] = MAX_DIRS + 1;
  }

  system("rm -rf files");
  mkdir("files", S_IRWXU);

  if (depth == 1)
    return 0;

  fill_directory(depth - 1, "files");
  fill_files(mode);
}
