/*
** EPITECH PROJECT, 2024
** ftrace
** File description:
** Whole file loaded in memory
*/

#ifndef FILE_BUFFER_H_
    #define FILE_BUFFER_H_

    #include <stddef.h>
    #include <stdint.h>

typedef enum load_status_e {
    LOAD_OK,
    LOAD_NOT_FOUND,
    LOAD_IS_DIRECTORY,
    LOAD_ERROR
} load_status_t;

typedef struct file_buffer_s {
    uint8_t *data;
    size_t size;
} file_buffer_t;

load_status_t file_buffer_load(const char *path, file_buffer_t *buffer);
void file_buffer_free(file_buffer_t *buffer);

#endif /* !FILE_BUFFER_H_ */
