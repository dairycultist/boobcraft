#ifndef EZARRAY_H
#define EZARRAY_H

typedef struct {

	char *data;
	int alloc_size;
	int byte_count;

} EZArray;

void append_ezarray(EZArray *array, void *data, int data_length);

#endif