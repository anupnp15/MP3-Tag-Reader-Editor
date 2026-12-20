
#include <stdio.h>
#include <string.h>
#include "mp3.h"

void write_size(unsigned char *size, int n)
{
    size[0] = (n >> 21) & 0x7F;
    size[1] = (n >> 14) & 0x7F;
    size[2] = (n >> 7)  & 0x7F;
    size[3] = n & 0x7F;
}

int get_size(unsigned char *size)
{
    return ((size[0] & 0x7F) << 21) |
           ((size[1] & 0x7F) << 14) |
           ((size[2] & 0x7F) << 7)  |
           (size[3] & 0x7F);
}

void copy_data(FILE *fp1, FILE *fp2, int n)
{
    char buffer[8192];
    int bytes;

    while (n > 0)
    {
        bytes = n > 8192 ? 8192 : n;

        if (fread(buffer, 1, bytes, fp1) != (size_t)bytes)
            break;

        fwrite(buffer, 1, bytes, fp2);

        n -= bytes;
    }
}

int edit_tags(char *option, char *new_data, char *filename)
{
    FILE *fp1;
    FILE *fp2;

    char id[5];
    char flag[2];

    unsigned char size[4];
    unsigned char header[10];

    unsigned int new_tag_size;

    long old_audio_start;
    long new_audio_start;
    long current_pos;
    long remaining;

    int old_size;
    int new_size;
    int found = 0;

    char tag[5];

    if (strcmp(option, "-t") == 0)
        strcpy(tag, "TIT2");
    else if (strcmp(option, "-a") == 0)
        strcpy(tag, "TPE1");
    else if (strcmp(option, "-A") == 0)
        strcpy(tag, "TALB");
    else if (strcmp(option, "-m") == 0)
        strcpy(tag, "TCON");
    else if (strcmp(option, "-y") == 0)
        strcpy(tag, "TYER");
    else if (strcmp(option, "-c") == 0)
        strcpy(tag, "COMM");
    else
    {
        printf("Invalid option\n");
        return 1;
    }

    fp1 = fopen(filename, "rb");

    if (fp1 == NULL)
    {
        printf("File not found\n");
        return 1;
    }

    fp2 = fopen("temp.mp3", "wb");

    if (fp2 == NULL)
    {
        printf("Unable to create temporary file\n");
        fclose(fp1);
        return 1;
    }

    // Read original ID3 header
    if (fread(header, 1, 10, fp1) != 10)
    {
        fclose(fp1);
        fclose(fp2);
        remove("temp.mp3");
        return 1;
    }

    // Get original ID3 tag size
    old_audio_start = 10 + get_size(&header[6]);

    // Copy header temporarily
    fwrite(header, 1, 10, fp2);

    // Read ID3 frames
    while (ftell(fp1) < old_audio_start)
    {
        if (fread(id, 1, 4, fp1) != 4)
            break;

        id[4] = '\0';

        // Padding reached
        if (id[0] == '\0')
        {
            fseek(fp1, -4, SEEK_CUR);
            break;
        }

        if (fread(size, 1, 4, fp1) != 4)
            break;

        if (fread(flag, 1, 2, fp1) != 2)
            break;

        old_size = get_size(size);

        if (old_size < 0 || ftell(fp1) + old_size > old_audio_start)
            break;

        if (strcmp(id, tag) == 0 && found == 0)
        {
            new_size = strlen(new_data) + 1;

            fwrite(id, 1, 4, fp2);

            write_size(size, new_size);
            fwrite(size, 1, 4, fp2);

            fwrite(flag, 1, 2, fp2);

            // Encoding byte
            fputc(0, fp2);

            // New metadata
            fwrite(new_data, 1, strlen(new_data), fp2);

            // Skip old frame data
            fseek(fp1, old_size, SEEK_CUR);

            found = 1;
        }
        else
        {
            fwrite(id, 1, 4, fp2);
            fwrite(size, 1, 4, fp2);
            fwrite(flag, 1, 2, fp2);

            copy_data(fp1, fp2, old_size);
        }
    }

    // Copy remaining tag data including padding
    current_pos = ftell(fp1);
    remaining = old_audio_start - current_pos;

    if (remaining > 0)
    {
        copy_data(fp1, fp2, remaining);
    }

    // Calculate new overall ID3 tag size
    new_audio_start = ftell(fp2);

    new_tag_size = new_audio_start - 10;

    // Update ID3v2.3 header size
    write_size(&header[6], new_tag_size);

    fseek(fp2, 0, SEEK_SET);
    fwrite(header, 1, 10, fp2);

    // Continue from new audio starting position
    fseek(fp2, new_audio_start, SEEK_SET);

    // Copy remaining MP3 audio data
    {
        char buffer[8192];
        size_t bytes;

        while ((bytes = fread(buffer, 1, sizeof(buffer), fp1)) > 0)
        {
            fwrite(buffer, 1, bytes, fp2);
        }
    }

    fclose(fp1);
    fclose(fp2);

    if (found == 0)
    {
        printf("Tag not found\n");
        remove("temp.mp3");
        return 1;
    }

    remove(filename);

    if (rename("temp.mp3", filename) != 0)
    {
        printf("File update failed\n");
        return 1;
    }


    return 0;
}
