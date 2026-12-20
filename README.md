<p align="center">
  <img src="assets/banner.svg" width="100%" alt="MP3 Tag Reader and Editor banner: a command-line ID3v2.3 metadata tool written in C, by ANOOP N P">
</p>
<p align="center">
  <a href="https://github.com/anupnp15/MP3-Tag-Reader-Editor">Source Code</a>
  &nbsp;&bull;&nbsp;
  <a href="#how-to-run">Compile and Run</a>
  &nbsp;&bull;&nbsp;
  <a href="https://github.com/anupnp15">Author</a>
</p>
<img src="assets/divider.svg" width="100%" alt="">
Overview
MP3 Tag Reader and Editor is a lightweight command-line application written in C that reads and edits MP3 metadata using the ID3v2.3 standard. It works directly on the binary file, without external libraries, to show low-level file handling and metadata manipulation.
<img src="assets/terminal.svg" width="100%" alt="Illustrative terminal session showing the view command and an edit command for sample.mp3">
<img src="assets/divider.svg" width="100%" alt="">
Why This Project
<img src="assets/why.svg" width="100%" alt="Six cards: the problem, why it was built, how it solves it, what it offers, where it can be used, and its scope">
In short, the project removes the need for a media player or tag library when you only want to read or change a few MP3 fields. It does this by working on the ID3v2.3 tag bytes directly, which also makes it a practical way to learn how MP3 metadata is laid out and how binary files are handled in C.
<img src="assets/divider.svg" width="100%" alt="">
How It Works
1. Validation
<img src="assets/how-validation.svg" width="100%" alt="Step 1, validation: the MP3 file and its ID3v2.3 header are checked">
2. Reading
<img src="assets/how-reading.svg" width="100%" alt="Step 2, reading: metadata is read from predefined frames such as TIT2 and TPE1">
3. Editing
<img src="assets/how-editing.svg" width="100%" alt="Step 3, editing: temporary file, update tag, copy remaining data, replace original">
<img src="assets/divider.svg" width="100%" alt="">
Core Logic
<details>
<summary>Show the simplified tag-reading logic (C)</summary>
The excerpt below is simplified to show the idea. It is not the full source code.
```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/* Frame sizes in ID3v2.3 are big-endian. */
static uint32_t be32(const unsigned char *b)
{
    return ((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) |
           ((uint32_t)b[2] << 8)  |  (uint32_t)b[3];
}

/* The tag size in the header stores 7 bits per byte. */
static uint32_t tag_size(const unsigned char *b)
{
    return ((uint32_t)b[0] << 21) | ((uint32_t)b[1] << 14) |
           ((uint32_t)b[2] << 7)  |  (uint32_t)b[3];
}

int view_tags(const char *path)
{
    unsigned char hdr[10], fh[10];
    FILE *fp = fopen(path, "rb");

    if (!fp)
        return -1;

    /* Validation: "ID3" marker and version 2.3 */
    if (fread(hdr, 1, 10, fp) != 10 || memcmp(hdr, "ID3", 3) != 0 || hdr[3] != 3) {
        fprintf(stderr, "Not an ID3v2.3 file\n");
        fclose(fp);
        return -1;
    }

    long end = 10 + (long)tag_size(hdr + 6);

    /* Read frames until the end of the tag */
    while (ftell(fp) + 10 <= end && fread(fh, 1, 10, fp) == 10 && fh[0] != 0) {
        uint32_t size = be32(fh + 4);
        char *data = malloc(size + 1);
        if (!data)
            break;
        fread(data, 1, size, fp);
        data[size] = '\0';

        if (memcmp(fh, "TIT2", 4) == 0)
            printf("Title : %s\n", data + 1);   /* skip encoding byte */
        else if (memcmp(fh, "TPE1", 4) == 0)
            printf("Artist: %s\n", data + 1);
        /* the other predefined frames are handled the same way */

        free(data);
    }
    fclose(fp);
    return 0;
}

```
</details>
<details>
<summary>Show the simplified tag-editing logic (C)</summary>
This excerpt is also simplified. It outlines the four editing steps and is not the full source code.
```c
#include <stdio.h>

int edit_tag(const char *path, const char *frame_id, const char *text)
{
    FILE *src = fopen(path, "rb");
    FILE *tmp = fopen("temp.mp3", "wb");

    /* 1. copy the ID3 header                                        */
    /* 2. copy each frame, writing `text` for `frame_id`             */
    /*    and updating the tag size in the header                    */
    /* 3. copy the remaining data unchanged                          */

    fclose(src);
    fclose(tmp);
    remove(path);               /* 4. replace the original file */
    rename("temp.mp3", path);
    return 0;
}
```
</details>
<img src="assets/divider.svg" width="100%" alt="">
Features
<img src="assets/features.svg" width="100%" alt="Feature cards: view metadata, edit tags, ID3v2.3 validation, binary-level access, temporary-file edits, command-line interface">
<img src="assets/divider.svg" width="100%" alt="">
Usage
Each command below is shown on its own. Replace `sample.mp3` with your file.
View Metadata
<img src="assets/usage-view.svg" width="100%" alt="Animated terminal typing ./mp3.exe -v sample.mp3">
```bash
./mp3.exe -v sample.mp3
```
<img src="assets/divider.svg" width="100%" alt="">
Edit Title
<img src="assets/usage-title.svg" width="100%" alt="Animated terminal typing ./mp3.exe -e -t "New Title" sample.mp3">
```bash
./mp3.exe -e -t "New Title" sample.mp3
```
<img src="assets/divider.svg" width="100%" alt="">
Edit Artist
<img src="assets/usage-artist.svg" width="100%" alt="Animated terminal typing ./mp3.exe -e -a "Artist Name" sample.mp3">
```bash
./mp3.exe -e -a "Artist Name" sample.mp3
```
<img src="assets/divider.svg" width="100%" alt="">
Edit Album
<img src="assets/usage-album.svg" width="100%" alt="Animated terminal typing ./mp3.exe -e -A "Album Name" sample.mp3">
```bash
./mp3.exe -e -A "Album Name" sample.mp3
```
<img src="assets/divider.svg" width="100%" alt="">
Edit Year
<img src="assets/usage-year.svg" width="100%" alt="Animated terminal typing ./mp3.exe -e -y "2025" sample.mp3">
```bash
./mp3.exe -e -y "2025" sample.mp3
```
<img src="assets/divider.svg" width="100%" alt="">
Edit Genre
<img src="assets/usage-genre.svg" width="100%" alt="Animated terminal typing ./mp3.exe -e -m "Genre" sample.mp3">
```bash
./mp3.exe -e -m "Genre" sample.mp3
```
<img src="assets/divider.svg" width="100%" alt="">
Edit Comments
<img src="assets/usage-comments.svg" width="100%" alt="Animated terminal typing ./mp3.exe -e -c "Comments" sample.mp3">
```bash
./mp3.exe -e -c "Comments" sample.mp3
```
<img src="assets/divider.svg" width="100%" alt="">
Technologies
<img src="assets/tech.svg" width="100%" alt="Technologies: C, ID3v2.3, MP3, and the C concepts used in the project">
<img src="assets/divider.svg" width="100%" alt="">
Validation and Limitations
<img src="assets/validation.svg" width="100%" alt="Cards covering file validation, header check, supported version and supported tags">
<img src="assets/divider.svg" width="100%" alt="">
Project Structure
<img src="assets/structure.svg" width="100%" alt="Animated project file tree with a short description for each file">
<img src="assets/divider.svg" width="100%" alt="">
Data Flow
<img src="assets/flow.svg" width="100%" alt="Data flow diagram: parse arguments, validate, read frames, then view the tags or edit through a temporary file">
<img src="assets/divider.svg" width="100%" alt="">

## How to Run

### Compile
```bash
make
```

### View Metadata
```bash
./a.out -v sample.mp3
```

### Edit Metadata
```bash
./a.out -e -t "New Title" sample.mp3
./a.out -e -a "Artist Name" sample.mp3
./a.out -e -A "Album Name" sample.mp3
./a.out -e -y "2025" sample.mp3
./a.out -e -m "Genre" sample.mp3
./a.out -e -c "Comments" sample.mp3
```

### Available Options

| Option | Field |
|---|---|
| `-t` | Title |
| `-a` | Artist |
| `-A` | Album |
| `-y` | Year |
| `-m` | Genre |
| `-c` | Comments |

<img src="assets/divider.svg" width="100%" alt="">

## Learning Outcomes

<img src="assets/outcomes.svg" width="100%" alt="Learning outcomes">

<img src="assets/divider.svg" width="100%" alt="">

<p align="center">
  <img src="assets/footer.svg" width="100%" alt="Footer">
</p>