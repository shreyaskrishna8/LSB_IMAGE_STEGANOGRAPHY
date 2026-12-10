#include <stdio.h>
#include <string.h>
#include<stdlib.h>
#include "encode.h"
#include "types.h"
#include "common.h"

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    char *extn;
    extn = strrchr(argv[2], '.');
    if (extn == NULL || strcmp(extn, ".bmp") != 0)
    {
        printf("Invalid source image. Use a .bmp file\n");
        return e_failure;
    }
    encInfo->src_image_fname = argv[2];

    extn = strrchr(argv[3], '.');
    if (extn == NULL || strcmp(extn, ".txt") != 0)
    {
        printf("Invalid secret file. Use a .txt file\n");
        return e_failure;
    }
    encInfo->secret_fname = argv[3];

    strcpy(encInfo->extn_secret_file, extn);
    if (argv[4] != NULL && strstr(argv[4], ".bmp") != NULL)
    {
        encInfo->stego_image_fname = argv[4];
    }
    else
    {
        encInfo->stego_image_fname = "stego.bmp";
    }

    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    if (open_files(encInfo) == e_failure)
    {
        printf("Unable to open files\n");
        return e_failure;
    }

    printf("Files opened successfully\n");

    if (check_capacity(encInfo) == e_failure)
    {
        printf("Image does not have enough capacity\n");
        goto cleanup;
    }

    if (copy_bmp_header(encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_failure)
        goto cleanup;

    if (encode_magic_string(MAGIC_STRING, encInfo) == e_failure)
        goto cleanup;

    if (encode_secret_file_extn(encInfo->extn_secret_file,encInfo) == e_failure)
        goto cleanup;

    if (encode_secret_file_size(encInfo->size_secret_file,encInfo) == e_failure)
        goto cleanup;

    if (encode_secret_file_data(encInfo) == e_failure)
        goto cleanup;

    if (copy_remaining_img_data(encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_failure)
        goto cleanup;

    printf("Encoding completed successfully\n");

    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);
    fclose(encInfo->fptr_stego_image);
    encInfo->fptr_src_image = NULL;
    encInfo->fptr_secret = NULL;
    encInfo->fptr_stego_image = NULL;

    return e_success;

cleanup:
    if (encInfo->fptr_src_image != NULL)fclose(encInfo->fptr_src_image);
    if (encInfo->fptr_secret != NULL)fclose(encInfo->fptr_secret);
    if (encInfo->fptr_stego_image != NULL)fclose(encInfo->fptr_stego_image);
    encInfo->fptr_src_image = NULL;
    encInfo->fptr_secret = NULL;
    encInfo->fptr_stego_image = NULL;

    return e_failure;
}

Status open_files(EncodeInfo *encInfo)
{
    encInfo->fptr_src_image =fopen(encInfo->src_image_fname, "rb");

    if (encInfo->fptr_src_image == NULL)
    {
        printf("Source image file not found\n");
        return e_failure;
    }

    encInfo->fptr_secret =fopen(encInfo->secret_fname, "rb");

    if (encInfo->fptr_secret == NULL)
    {
        printf("Secret file not found\n");
        fclose(encInfo->fptr_src_image);
        encInfo->fptr_src_image = NULL;
        return e_failure;
    }

    encInfo->fptr_stego_image =fopen(encInfo->stego_image_fname, "wb");

    if (encInfo->fptr_stego_image == NULL)
    {
        printf("Unable to create output image\n");
        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        encInfo->fptr_src_image = NULL;
        encInfo->fptr_secret = NULL;
        return e_failure;
    }

    return e_success;
}


Status check_capacity(EncodeInfo *encInfo)
{
    fseek(encInfo->fptr_secret, 0, SEEK_END);
    encInfo->size_secret_file = ftell(encInfo->fptr_secret);
    rewind(encInfo->fptr_secret);
    long size_of_info = strlen(MAGIC_STRING)+ strlen(encInfo->extn_secret_file)+ sizeof(int)+ encInfo->size_secret_file;
    uint image_size = get_image_size_for_bmp(encInfo->fptr_src_image);

    if (image_size >= size_of_info * 8)
    {
        return e_success;
    }

    return e_failure;
}


Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char arr[54];
    rewind(fptr_src_image);
    if (fread(arr, 1, 54, fptr_src_image) != 54)
    {
        return e_failure;
    }
    if (fwrite(arr, 1, 54, fptr_dest_image) != 54)
    {
        return e_failure;
    }

    return e_success;
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    if (encode_data_to_image((char *)magic_string,strlen(magic_string),encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_failure)
    {
        return e_failure;
    }

    return e_success;
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    if (encode_data_to_image((char *)file_extn,strlen(file_extn), encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_failure)
    {
        return e_failure;
    }

    return e_success;
}
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    int size = (int)file_size;

    if (encode_data_to_image((char *)&size,sizeof(size),encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_failure)
    {
        return e_failure;
    }

    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char ch;
    rewind(encInfo->fptr_secret);
    while (fread(&ch, 1, 1, encInfo->fptr_secret) == 1)
    {
        if (encode_data_to_image(&ch, 1,encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_failure)
        {
            return e_failure;
        }
    }
    return e_success;
}

Status encode_data_to_image(char *data, int size,FILE *fptr_src_image,FILE *fptr_stego_image)
{
    char image_buffer[8];
    for (int i = 0; i < size; i++)
    {
        if (fread(image_buffer, 1, 8, fptr_src_image) != 8)
        {
            return e_failure;
        }
        if (encode_byte_to_lsb(data[i], image_buffer) == e_failure)
        {
            return e_failure;
        }
        if (fwrite(image_buffer, 1, 8, fptr_stego_image) != 8)
        {
            return e_failure;
        }
    }
    return e_success;
}


Status encode_byte_to_lsb(char data, char *image_buffer)
{
    unsigned char byte = (unsigned char)data;
    for (int i = 0; i < 8; i++)
    {
        image_buffer[i] = (image_buffer[i] & 0xFE) |((byte >> (7 - i)) & 1);
    }

    return e_success;
}

uint get_file_size(FILE *fptr)
{
    fseek(fptr, 0, SEEK_END);
    uint size = ftell(fptr);
    rewind(fptr);

    return size;
}

uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint file_size;
    uint pixel_offset;
    fseek(fptr_image, 2, SEEK_SET);
    fread(&file_size, sizeof(uint), 1, fptr_image);
    fseek(fptr_image, 10, SEEK_SET);
    fread(&pixel_offset, sizeof(uint), 1, fptr_image);

    rewind(fptr_image);

    return file_size - pixel_offset;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char buffer[1024];
    size_t bytes_read;

    while ((bytes_read = fread(buffer, 1, sizeof(buffer),fptr_src)) > 0)
    {
        if (fwrite(buffer, 1, bytes_read, fptr_dest) != bytes_read)
        {
            return e_failure;
        }
    }

    if (ferror(fptr_src))
    {
        return e_failure;
    }

    return e_success;
}