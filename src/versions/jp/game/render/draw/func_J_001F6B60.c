#include "versions/jp.h"
/* How wide a text is, for at most `count` characters. A mark that changes the sound of a letter (characters 189 and
   190) stands at the end of the letter before it. */
int measure_text_width_jp(unsigned char *str, int count, signed char *table) {
    int width = 0;
    int i = 0;
    unsigned char *p;

    if (count != 0 && *str != 0) {
        p = str;
        do {
            int c = *p;
            int w = table[(c << 2) + 3];

            if (w != 0) {
                int is_mark = (unsigned char)c == 189 || (unsigned char)c == 190;
                int mark = c;

                if (is_mark) {
                    int prev = p[-1];
                    int sum;

                    c = table[prev * 4 + 0x203] - table[prev * 4 + 3] + 4;
                    if (mark == 190) {
                        sum = width + 1;
                        sum += c;
                    } else {
                        sum = width + c;
                    }
                    width = sum;
                } else {
                    width += w;
                }
            }
            i++;
            if (i == count) {
                break;
            }
            p++;
        } while (*p != 0);
    }
    return width;
}
