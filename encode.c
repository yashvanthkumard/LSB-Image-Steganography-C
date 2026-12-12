#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include "common.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

/* Returns the size of the file and moves the pointer back to the start */
uint get_file_size(FILE *fptr)
{
    uint size;
    fseek(fptr, 0, SEEK_END);
    size = ftell(fptr);
    // reset, otherwise reading the secret data later gets nothing
    fseek(fptr, 0, SEEK_SET);
    return size;
}

/*
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);
        return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);
        return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);
        return e_failure;
    }

    // No failure return e_success
    return e_success;
}

/* -e for encoding, -d for decoding */
OperationType check_operation_type(char *argv[])
{
    if (strcmp(argv[1], "-e") == 0)
    {
        return e_encode;
    }
    else if (strcmp(argv[1], "-d") == 0)
    {
        return e_decode;
    }
    return e_unsupported;
}

/* ./a.out -e <.bmp file> <.txt file> [output .bmp] */
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    if (strstr(argv[2], ".bmp") != NULL)
    {
        encInfo->src_image_fname = argv[2];
        if (strstr(argv[3], ".txt") != NULL)
        {
            encInfo->secret_fname = argv[3];
            // output name is optional
            if (argv[4] == NULL)
            {
                encInfo->stego_image_fname = "default.bmp";
            }
            else if (strstr(argv[4], ".bmp") != NULL)
            {
                encInfo->stego_image_fname = argv[4];
            }
            else
            {
                return e_failure;
            }
        }
        else
        {
            return e_failure;
        }
    }
    else
    {
        return e_failure;
    }
    return e_success;
}

/* Every secret byte needs 8 image bytes, so check everything fits first */
Status check_capacity(EncodeInfo *encInfo)
{
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);
    encInfo->extn_size = 4; // ".txt"

    printf("Image size : %u\n", encInfo->image_capacity);
    printf("Sec file size : %ld\n", encInfo->size_secret_file);

    // header + (magic + extn size + extn + file size + data) * 8
    if (encInfo->image_capacity > (54 + ((2 + sizeof(int) + encInfo->extn_size + sizeof(int) + encInfo->size_secret_file) * 8)))
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}

/* First 54 bytes are the BMP header, copy them as it is */
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char arr[54];
    // pointer is at 26 after reading width/height, so go back to start
    fseek(fptr_src_image, 0, SEEK_SET);
    fread(arr, 54, 1, fptr_src_image);
    fwrite(arr, 54, 1, fptr_dest_image);
    return e_success;
}

/* Put each bit of data into the LSB of one image byte (bit 0 first) */
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    for (int i = 0; i < 8; i++)
    {
        if (data & (1 << i))
        {
            image_buffer[i] = (image_buffer[i] & 0xFE) | 1;
        }
        else
        {
            image_buffer[i] = (image_buffer[i] & 0xFE) | 0;
        }
    }
    return e_success;
}

/* Same as above but for an int, so 32 image bytes */
Status encode_int_to_lsb(int size, char *image_buffer)
{
    for (int i = 0; i < 32; i++)
    {
        if (size & (1 << i))
        {
            image_buffer[i] = (image_buffer[i] & 0xFE) | 1;
        }
        else
        {
            image_buffer[i] = (image_buffer[i] & 0xFE) | 0;
        }
    }
    return e_success;
}

/* For each character: read 8 bytes, hide it, write the 8 bytes */
Status encode_data_to_image(char *data, int size, FILE *fptr_src_image, FILE *fptr_stego_image)
{
    char buffer[8];
    for (int i = 0; i < size; i++)
    {
        fread(buffer, 8, 1, fptr_src_image);
        encode_byte_to_lsb(data[i], buffer);
        fwrite(buffer, 8, 1, fptr_stego_image);
    }
    return e_success;
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    if (encode_data_to_image((char *)magic_string, strlen(magic_string), encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}

/* Decoder needs this to know how many extension chars to read */
Status encode_secret_file_extn_size(EncodeInfo *encInfo)
{
    char buffer[32];
    fread(buffer, 32, 1, encInfo->fptr_src_image);
    encode_int_to_lsb(encInfo->extn_size, buffer);
    fwrite(buffer, 32, 1, encInfo->fptr_stego_image);
    return e_success;
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    if (encode_data_to_image((char *)file_extn, encInfo->extn_size, encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}

/* Decoder needs this to know how many data chars to read */
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char buffer[32];
    fread(buffer, 32, 1, encInfo->fptr_src_image);
    encode_int_to_lsb(file_size, buffer);
    fwrite(buffer, 32, 1, encInfo->fptr_stego_image);
    return e_success;
}

/* secret_data is 1 byte, so read and hide one character at a time */
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    for (int i = 0; i < encInfo->size_secret_file; i++)
    {
        fread(encInfo->secret_data, 1, 1, encInfo->fptr_secret);
        encode_data_to_image(encInfo->secret_data, 1, encInfo->fptr_src_image, encInfo->fptr_stego_image);
    }
    return e_success;
}

/* Rest of the image is copied without any change */
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;
    while (fread(&ch, 1, 1, fptr_src))
    {
        fwrite(&ch, 1, 1, fptr_dest);
    }
    return e_success;
}

/* Each step runs only if the previous one succeeded */
Status do_encoding(EncodeInfo *encInfo)
{
    if (open_files(encInfo) == e_success)
    {
        printf("Open file success\n");
        if (check_capacity(encInfo) == e_success)
        {
            printf("Check capacity success\n");
            if (copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
            {
                printf("Copy bmp header success\n");
                if (encode_magic_string(MAGIC_STRING, encInfo) == e_success)
                {
                    printf("Encode Magic string success\n");
                    if (encode_secret_file_extn_size(encInfo) == e_success)
                    {
                        printf("Encode sec file extn size is success\n");
                        if (encode_secret_file_extn(strstr(encInfo->secret_fname, ".txt"), encInfo) == e_success)
                        {
                            printf("Encode sec file extn is success\n");
                            if (encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_success)
                            {
                                printf("Encode sec file size is success\n");
                                if (encode_secret_file_data(encInfo) == e_success)
                                {
                                    printf("Encode sec file data is success\n");
                                    if (copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
                                    {
                                        printf("Copy remaining data is success\n");
                                        fclose(encInfo->fptr_src_image);
                                        fclose(encInfo->fptr_secret);
                                        fclose(encInfo->fptr_stego_image);
                                        return e_success;
                                    }
                                    else
                                    {
                                        printf("Copy remaining data is failure\n");
                                    }
                                }
                                else
                                {
                                    printf("Encode sec file data is failure\n");
                                }
                            }
                            else
                            {
                                printf("Encode sec file size is failure\n");
                            }
                        }
                        else
                        {
                            printf("Encode sec file extn is failure\n");
                        }
                    }
                    else
                    {
                        printf("Encode sec file extn size is failure\n");
                    }
                }
                else
                {
                    printf("Encode Magic string failure\n");
                }
            }
            else
            {
                printf("Copy bmp header failure\n");
            }
        }
        else
        {
            printf("Check capacity failure\n");
        }
    }
    else
    {
        printf("Open file Failure\n");
    }
    return e_failure;
}