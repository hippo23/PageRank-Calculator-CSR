typedef struct FileLink {
  char path[1024]; // path to the file
  char name[1024]; // name of file
  char *inlink[1000]; // list of names of files that point TO THIS FILE
  char *outlink[1000]; // list of names of files that THIS FILE POINTS TO
  int in_w; // index to which we write in the inlink array
  int in_r; // index from which we read from the inlink array
  int out_w; // index to which we write in the outlink array
  int out_r; // index from which we read from in the outlink array
} FileLink;

typedef struct t1_inputs {
  int *output;
  int thread_id; // for printing
} t1_inputs;