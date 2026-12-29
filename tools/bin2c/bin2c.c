#include <stdio.h>
#include <stdlib.h>

static int convert(FILE *in, FILE *out, int columns)
{
    int ch, count = 0, width = columns > 1 ? columns : 16;
    while ((ch = fgetc(in)) != EOF) {
        if (columns) {
            int hi = fgetc(in);
            if (hi == EOF)
                return 0;
            ch |= hi << 8;
        }
        if (count % width == 0)
            fputs(columns > 1 ? "    { " : "    ", out);
        fprintf(out, columns ? "0x%04X" : "0x%02X", (unsigned)ch);
        if (++count % width == 0)
            fputs(columns > 1 ? " },\n" : ",\n", out);
        else
            fputc(',', out);
    }
    if (count % width)
        fputc('\n', out);
    return count && (columns < 2 || count % width == 0) && !ferror(in) && !ferror(out);
}

int main(int argc, char **argv)
{
    if (argc < 3 || argc > 5) {
        fprintf(stderr, "Usage: bin2c input output [halfword-columns [expected-bytes]]\n");
        return 1;
    }
    int columns = 0;
    if (argc >= 4) {
        char *end;
        long value = strtol(argv[3], &end, 10);
        if (*end || !*argv[3] || value < 0 || value > 65535)
            return 1;
        columns = (int)value;
    }
    FILE *in = fopen(argv[1], "rb");
    if (!in) {
        perror(argv[1]);
        return 1;
    }
    if (argc == 5) {
        char *end;
        long expected = strtol(argv[4], &end, 10);
        if (*end || expected <= 0 || fseek(in, 0, SEEK_END) || ftell(in) != expected) {
            fprintf(stderr, "%s: expected %ld bytes\n", argv[1], expected);
            fclose(in);
            return 1;
        }
        rewind(in);
    }
    FILE *out = fopen(argv[2], "wb");
    if (!out) {
        perror(argv[2]);
        fclose(in);
        return 1;
    }
    int ok = convert(in, out, columns);
    fclose(in);
    if (fclose(out) || !ok) {
        fprintf(stderr, "%s: incomplete input or write error\n", argv[1]);
        remove(argv[2]);
        return 1;
    }
    return 0;
}
