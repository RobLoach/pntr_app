// Reads the GIFs that the tests record. Include it after pntr_app.h and string.h.
#ifndef PNTR_APP_TEST_GIF_H__
#define PNTR_APP_TEST_GIF_H__

/**
 * Walk a GIF file, to count its frames and add up how long they last.
 *
 * @param data The GIF file.
 * @param size The size of the file.
 * @param width Set to the width of the GIF.
 * @param height Set to the height of the GIF.
 * @param frames Set to how many frames the GIF has.
 * @param hundredths Set to the delays of the frames added together, in hundredths of a second.
 * @param shortest Set to the shortest delay of any frame, in hundredths of a second.
 * @param color Set to the first color in the palette of the first frame, after the transparent one it starts with.
 *
 * @return True when the file is a GIF that's complete, right up to its trailer.
 */
static bool ParseGif(const unsigned char* data, unsigned int size, int* width, int* height, int* frames, int* hundredths, int* shortest, pntr_color* color) {
    if (data == NULL || size < 13 || memcmp(data, "GIF89a", 6) != 0) {
        return false;
    }

    *width = data[6] | (data[7] << 8);
    *height = data[8] | (data[9] << 8);
    *frames = 0;
    *hundredths = 0;
    *shortest = 65536;

    // The header, then the global palette, if there is one.
    unsigned int i = 13;
    if (data[10] & 0x80) {
        i += 3u << ((data[10] & 7) + 1);
    }

    while (i < size) {
        unsigned char block = data[i++];
        if (block == 0x3B) {
            // The trailer, which has to be the last byte.
            return i == size;
        }

        if (block == 0x21) {
            // An extension, where the graphic control one has the delay of the next frame.
            if (i + 4 >= size) {
                return false;
            }
            if (data[i] == 0xF9) {
                int delay = data[i + 3] | (data[i + 4] << 8);
                *hundredths += delay;
                if (delay < *shortest) {
                    *shortest = delay;
                }
            }
            i++;
        }
        else if (block == 0x2C) {
            // A frame: where it goes, then its own palette, then the smallest code size.
            if (i + 9 >= size) {
                return false;
            }
            unsigned char flags = data[i + 8];
            i += 9;
            if (flags & 0x80) {
                if (*frames == 0 && i + 6 <= size) {
                    *color = pntr_new_color(data[i + 3], data[i + 4], data[i + 5], 255);
                }
                i += 3u << ((flags & 7) + 1);
            }
            i++;
            (*frames)++;
        }
        else {
            return false;
        }

        // The blocks of data, which end with an empty one.
        while (i < size && data[i] != 0) {
            i += data[i] + 1u;
        }
        i++;
    }

    return false;
}

#endif  // PNTR_APP_TEST_GIF_H__
