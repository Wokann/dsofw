#ifndef COLOR_H
#define COLOR_H

/* DS palette entries use five bits per channel. / DS 调色板每个通道占 5 位。 */
#define RGB(r, g, b) ((r) | ((g) << 5) | ((b) << 10))

#endif
