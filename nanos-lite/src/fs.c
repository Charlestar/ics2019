#include "fs.h"

typedef size_t (*ReadFn) (void *buf, size_t offset, size_t len);
typedef size_t (*WriteFn) (const void *buf, size_t offset, size_t len);

typedef struct {
  char *name;         // 文件名
  size_t size;        // 文件大小
  size_t disk_offset; // 文件在ramdisk中的偏移
  size_t open_offset; // 文件被打开之后的读写指针
  ReadFn read;
  WriteFn write;
} Finfo;

enum {FD_STDIN, FD_STDOUT, FD_STDERR, FD_FB};

size_t invalid_read(void *buf, size_t offset, size_t len) {
  panic("should not reach here");
  return 0;
}

size_t invalid_write(const void *buf, size_t offset, size_t len) {
  panic("should not reach here");
  return 0;
}

/* This is the information about all files in disk. */
static Finfo file_table[] __attribute__((used)) = {
  {"stdin", 0, 0, 0, invalid_read, invalid_write},
  {"stdout", 0, 0, 0, invalid_read, serial_write},
  {"stderr", 0, 0, 0, invalid_read, serial_write},
  {"/dev/events", 0, 0, 0, events_read, invalid_write},
  {"/dev/fb", 0, 0, 0, invalid_read, fb_write},
  {"/dev/fbsync", 0, 0, 0, invalid_read, fbsync_write},
  {"/proc/dispinfo", 0, 0, 0, dispinfo_read, invalid_write},
#include "files.h"
};

#define NR_FILES (sizeof(file_table) / sizeof(file_table[0]))
#define min(a, b) ((a) < (b) ? (a) : (b))

void init_fs() {
  // TODO: initialize the size of /dev/fb
  /*
  int fd = 0;
  for (int i = 0; i < NR_FILES; i++){
    if (strcmp(file_table[i].name, "/dev/fb") == 0) {
      fd = i;
      break;
    }
  }
  file_table[fd].size = screen_height() * screen_width() * 32;
  */
  //file_table[4].size = screen_height() * screen_width() * 4;
  int fd = fs_open("/dev/fb", 0, 0);
  file_table[fd].size = 4 * screen_height() * screen_width();
  fd = fs_open("/proc/dispinfo", 0, 0);
  file_table[fd].size = 20;
}

int fs_open(const char *pathname, int flags, int mode) {
  int fd = -1;
  for (int i = 0; i < NR_FILES; i++){
    if (strcmp(file_table[i].name, pathname) == 0) {
      fd = i;
      break;
    }
  }
  if (fd == -1) {
    panic ("File %s not exist", pathname);
  }
  else {
    file_table[fd].open_offset = 0;
    Log("File %s opened", pathname);
  }

  return fd;
}

size_t fs_read(int fd, void *buf, size_t len) {
  if (fd >= NR_FILES) {
    return -1;
  }
  size_t readlen = 0;
  if (file_table[fd].read) {
    readlen = file_table[fd].read(buf, file_table[fd].open_offset, len);
  }
  else {
    size_t left = file_table[fd].size - file_table[fd].open_offset;
    readlen = min(len, left);
    ramdisk_read(buf, file_table[fd].disk_offset + file_table[fd].open_offset, readlen);
  }
  file_table[fd].open_offset += readlen;
  // Log("Now open_offset = %d", file_table[fd].open_offset);
  return readlen;
}

size_t fs_write(int fd, const void *buf, size_t len) {
  if (fd >= NR_FILES) {
    return -1;
  } // file not exit
  size_t writelen = 0;
  if (file_table[fd].write) {
    writelen = file_table[fd].write(buf, file_table[fd].open_offset, len);
  }
  else {
    size_t left = file_table[fd].size - file_table[fd].open_offset;
    writelen = min(len, left);
    ramdisk_write(buf, file_table[fd].disk_offset + file_table[fd].open_offset, writelen);
  }
  file_table[fd].open_offset += writelen;
  return writelen;
}

size_t fs_lseek(int fd, size_t offset, int whence) {
  if (fd >= NR_FILES) {
    return -1;
  }
  switch (whence) {
    case SEEK_SET: file_table[fd].open_offset = offset; break;
    case SEEK_CUR: file_table[fd].open_offset += offset; break;
    case SEEK_END: file_table[fd].open_offset = file_table[fd].size + offset; break;
    default: assert(0);
  }
  if (file_table[fd].open_offset <= file_table[fd].size){
    // Log("Now open_offset = %d", file_table[fd].open_offset);
    return file_table[fd].open_offset;
  }
  else {
    return -1;
  }
  
}

int fs_close(int fd) {
  file_table[fd].open_offset = 0;
  return 0;
}