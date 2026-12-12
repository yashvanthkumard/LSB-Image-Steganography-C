#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "types.h"
#include "common.h"

/* ./a.out -d <.bmp file> [output name] */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    if (strstr(argv[2], ".bmp") != NULL)
    {
        decInfo->stego_image_fname = argv[2];
        // extension gets added later, after decoding it
        if (argv[3] == NULL)
        {
            decInfo->output_user_fname = "default";
        }
        else
        {
            decInfo->output_user_fname = argv[3];
        }
    }
    else
    {
        return e_failure;
    }
    return e_success;
}

/* Only the stego image here, output file is created after the extn is known */
Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "r");
    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);
        return e_failure;
    }
    return e_success;
}

/* Nothing is hidden in the header */
Status skip_bmp_header(FILE *fptr_stego_image)
{
    fseek(fptr_stego_image, 54, SEEK_SET);
    return e_success;
}

/* LSB of byte i becomes bit i of the character */
char decode_byte_to_lsb(char *image_buffer)
{
    char ch = 0;
    for (int i = 0; i < 8; i++)
    {
        if (image_buffer[i] & 1)
        {
            ch = ch | (1 << i);
        }
    }
    return ch;
}

/* Same for an int, 32 bytes */
int decode_int_to_lsb(char *image_buffer)
{
    int num = 0;
    for (int i = 0; i < 32; i++)
    {
        if (image_buffer[i] & 1)
        {
            num = num | (1 << i);
        }
    }
    return num;
}

/* 8 image bytes -> 1 character, repeated size times */
Status decode_data_from_image(char *data, int size, FILE *fptr_stego_image)
{
    char buffer[8];
    for (int i = 0; i < size; i++)
    {
        fread(buffer, 8, 1, fptr_stego_image);
        data[i] = decode_byte_to_lsb(buffer);
    }
    return e_success;
}

/* If this doesn't match, the image has nothing hidden in it */
Status decode_magic_string(DecodeInfo *decInfo)
{
    char magic[3];
    decode_data_from_image(magic, strlen(MAGIC_STRING), decInfo->fptr_stego_image);
    magic[strlen(MAGIC_STRING)] = '\0';

    if (strcmp(magic, MAGIC_STRING) == 0)
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}

Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    char buffer[32];
    fread(buffer, 32, 1, decInfo->fptr_stego_image);
    decInfo->extn_size = decode_int_to_lsb(buffer);
    return e_success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    decode_data_from_image(decInfo->extn_secret_file, decInfo->extn_size, decInfo->fptr_stego_image);
    decInfo->extn_secret_file[decInfo->extn_size] = '\0';
    return e_success;
}

/* user name (or "default"), drop any extension the user typed, add the decoded one */
Status create_output_file(DecodeInfo *decInfo)
{
    strcpy(decInfo->output_fname, decInfo->output_user_fname);

    char *dot = strchr(decInfo->output_fname, '.');
    if (dot != NULL)
    {
        *dot = '\0';
    }

    strcat(decInfo->output_fname, decInfo->extn_secret_file);

    decInfo->fptr_output = fopen(decInfo->output_fname, "w");
    if (decInfo->fptr_output == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->output_fname);
        return e_failure;
    }
    printf("Output file : %s\n", decInfo->output_fname);
    return e_success;
}

Status decode_secret_file_size(DecodeInfo *decInfo)
{
    char buffer[32];
    fread(buffer, 32, 1, decInfo->fptr_stego_image);
    decInfo->size_secret_file = decode_int_to_lsb(buffer);
    return e_success;
}

/* Decode one character at a time and write it straight to the output file */
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char buffer[8];
    char ch;
    for (int i = 0; i < decInfo->size_secret_file; i++)
    {
        fread(buffer, 8, 1, decInfo->fptr_stego_image);
        ch = decode_byte_to_lsb(buffer);
        fwrite(&ch, 1, 1, decInfo->fptr_output);
    }
    return e_success;
}

/* Same order as encoding */
Status do_decoding(DecodeInfo *decInfo)
{
    if (open_decode_files(decInfo) == e_success)
    {
        printf("Open file success\n");
        if (skip_bmp_header(decInfo->fptr_stego_image) == e_success)
        {
            printf("Skip bmp header success\n");
            if (decode_magic_string(decInfo) == e_success)
            {
                printf("Decode Magic string success\n");
                if (decode_secret_file_extn_size(decInfo) == e_success)
                {
                    printf("Decode sec file extn size is success : %d\n", decInfo->extn_size);
                    if (decode_secret_file_extn(decInfo) == e_success)
                    {
                        printf("Decode sec file extn is success : %s\n", decInfo->extn_secret_file);
                        if (create_output_file(decInfo) == e_success)
                        {
                            printf("Create output file success\n");
                            if (decode_secret_file_size(decInfo) == e_success)
                            {
                                printf("Decode sec file size is success : %ld\n", decInfo->size_secret_file);
                                if (decode_secret_file_data(decInfo) == e_success)
                                {
                                    printf("Decode sec file data is success\n");
                                    fclose(decInfo->fptr_stego_image);
                                    fclose(decInfo->fptr_output);
                                    return e_success;
                                }
                                else
                                {
                                    printf("Decode sec file data is failure\n");
                                }
                            }
                            else
                            {
                                printf("Decode sec file size is failure\n");
                            }
                        }
                        else
                        {
                            printf("Create output file failure\n");
                        }
                    }
                    else
                    {
                        printf("Decode sec file extn is failure\n");
                    }
                }
                else
                {
                    printf("Decode sec file extn size is failure\n");
                }
            }
            else
            {
                printf("Decode Magic string failure : Not a stego image\n");
            }
        }
        else
        {
            printf("Skip bmp header failure\n");
        }
    }
    else
    {
        printf("Open file Failure\n");
    }
    return e_failure;
}