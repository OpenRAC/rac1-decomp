#ifndef ENUMS_FILE_FLAGS_H
#define ENUMS_FILE_FLAGS_H

/* How sceOpen opens a file (our names). */
enum FileFlags { FILE_READ = 0x1, FILE_WRITE = 0x2, FILE_APPEND = 0x100, FILE_CREATE = 0x200 };

/* Where sceLseek counts from (our names). */
enum FileSeek { FILE_FROM_START = 0, FILE_FROM_HERE = 1, FILE_FROM_END = 2 };

#endif /* ENUMS_FILE_FLAGS_H */
