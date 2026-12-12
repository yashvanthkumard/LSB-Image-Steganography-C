#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"

static void print_usage(void)
{
    printf("Encoding: ./a.out -e <.bmp file> <.txt file> [output file]\n");
    printf("Decoding: ./a.out -d <.bmp file> [output file]\n");
}

int main(int argc, char *argv[])
{
    EncodeInfo encode;
    DecodeInfo decode;

    // ./a.out alone would crash on argv[1]
    if (argc < 2)
    {
        print_usage();
        return 1;
    }

    int ret = check_operation_type(argv);
    if (ret == e_encode)
    {
        if (argc < 4 || argc > 5)
        {
            print_usage();
            return 1;
        }
        printf("Selected Encoding\n");
        if (read_and_validate_encode_args(argv, &encode) == e_success)
        {
            printf("Read and validate Success\n");
            if (do_encoding(&encode) == e_success)
            {
                printf("Do encoding Success\n");
            }
            else
            {
                printf("Do encoding Failure\n");
            }
        }
        else
        {
            printf("Read and validate Failure\n");
        }
    }
    else if (ret == e_decode)
    {
        if (argc < 3 || argc > 4)
        {
            print_usage();
            return 1;
        }
        printf("Selected Decoding\n");
        if (read_and_validate_decode_args(argv, &decode) == e_success)
        {
            printf("Read and validate Success\n");
            if (do_decoding(&decode) == e_success)
            {
                printf("Do decoding Success\n");
            }
            else
            {
                printf("Do decoding Failure\n");
            }
        }
        else
        {
            printf("Read and validate Failure\n");
        }
    }
    else
    {
        printf("Invalid option\n");
        print_usage();
    }

    return 0;
}