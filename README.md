# LSB Image Steganography

A command line tool in C that hides a text file inside a 24-bit BMP image and gets it back.
The secret is stored in the least significant bit (LSB) of the image bytes, so the
picture looks exactly the same after encoding.

## How it works

A BMP file has a 54-byte header followed by raw pixel data (3 bytes per pixel: B, G, R).
The header is copied as it is. Every bit of the secret goes into the LSB of one pixel
byte, so one secret byte needs 8 image bytes and each byte changes by at most 1.

What gets hidden, in order:

| Part | Size | Image bytes |
|---|---|---|
| Magic string `#*` | 2 bytes | 16 |
| Extension size | int | 32 |
| Extension (`.txt`) | 4 bytes | 32 |
| Secret file size | int | 32 |
| Secret file data | n bytes | n x 8 |

Decoding skips the header and reads the LSBs back in the same order. If the magic
string doesn't match, the image has nothing hidden and decoding stops.

## Build

```
gcc test_encode.c encode.c decode.c
```

## Usage

```
./a.out -e <.bmp file> <.txt file> [output file]
./a.out -d <.bmp file> [output file]
```

Default output names: `default.bmp` for encoding, `default` + decoded extension for decoding.

## Example

```
$ ./a.out -e beautiful.bmp secret.txt stego.bmp
...
Do encoding Success

$ ./a.out -d stego.bmp decode
...
Output file : decode.txt
Do decoding Success

$ diff secret.txt decode.txt
$
```

## Files

| File | Contents |
|---|---|
| `types.h` | `uint`, `Status`, `OperationType` |
| `common.h` | Magic string |
| `encode.h` / `encode.c` | Encoding structure and functions |
| `decode.h` / `decode.c` | Decoding structure and functions |
| `test_encode.c` | `main()` and argument handling |

## Concepts used

File I/O (`fopen`, `fseek`, `ftell`, `fread`, `fwrite`), bitwise operations,
structures, command line arguments, BMP header parsing, multi-file C programs.

## Limitations

- Only `.txt` secret files and uncompressed 24-bit BMP images.
- The data is hidden, not encrypted.
- Converting the stego image to a compressed format (like JPEG) destroys the hidden data.