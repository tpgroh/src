#pragma once

#define error(fmt, ...) fprintf(stderr, "[E] %s:%d : " fmt "\n", __FILE__, __LINE__, ##__VA_ARGS__ )
#define  warn(fmt, ...) fprintf(stderr, "[W] %s:%d : " fmt "\n", __FILE__, __LINE__, ##__VA_ARGS__ )
#define  info(fmt, ...) fprintf(stderr, "[I] %s:%d : " fmt "\n", __FILE__, __LINE__, ##__VA_ARGS__ )
