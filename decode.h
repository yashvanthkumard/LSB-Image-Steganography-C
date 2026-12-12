#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include "types.h"

#define MAX_DECODE_EXTN_SIZE 10
#define MAX_OUTPUT_FNAME_SIZE 100

/* Everything needed while decoding */
typedef struct _DecodeInfo
{
    /* Stego image */
    char *stego_image_fname;
    FILE *fptr_stego_image;

    /* Values read back from the image */
    int extn_size;
    char extn_secret_file[MAX_DECODE_EXTN_SIZE];
    long size_secret_file;

    /* Output file (user name or "default" + decoded extension) */
    char *output_user_fname;
    char output_fname[MAX_OUTPUT_FNAME_SIZE];
    FILE *fptr_output;

} DecodeInfo;

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);
Status do_decoding(DecodeInfo *decInfo);
Status open_decode_files(DecodeInfo *decInfo);
Status skip_bmp_header(FILE *fptr_stego_image);

Status decode_magic_string(DecodeInfo *decInfo);
Status decode_secret_file_extn_size(DecodeInfo *decInfo);
Status decode_secret_file_extn(DecodeInfo *decInfo);
Status create_output_file(DecodeInfo *decInfo);
Status decode_secret_file_size(DecodeInfo *decInfo);
Status decode_secret_file_data(DecodeInfo *decInfo);

Status decode_data_from_image(char *data, int size, FILE *fptr_stego_image);
char decode_byte_to_lsb(char *image_buffer);
int decode_int_to_lsb(char *image_buffer);

#endif