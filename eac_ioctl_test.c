/*
 * eac_ioctl_test.c - read/write MT6572 analog audio regs via /dev/eac.
 * Usage: eac_ioctl_test get <off_hex> | set <off_hex> <val_hex> <mask_hex>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include "aud_ioctl.h"

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage: %s get <off_hex> | set <off_hex> <val_hex> <mask_hex>\n", argv[0]);
        return 1;
    }
    int fd = open("/dev/eac", O_RDWR);
    if (fd < 0) { perror("open /dev/eac"); return 1; }
    Register_Control r;
    memset(&r, 0, sizeof(r));
    r.offset = (unsigned int)strtoul(argv[2], NULL, 16);
    if (!strcmp(argv[1], "get")) {
        r.mask = 0xffffffff;
        if (ioctl(fd, GET_ANAAFE_REG, &r) < 0) { perror("ioctl GET"); return 1; }
        printf("REG 0x%x = 0x%x\n", r.offset, r.value);
    } else if (!strcmp(argv[1], "set")) {
        r.value  = (unsigned int)strtoul(argv[3], NULL, 16);
        r.mask   = (unsigned int)strtoul(argv[4], NULL, 16) | 0xffff0000u;
        if (ioctl(fd, SET_ANAAFE_REG, &r) < 0) { perror("ioctl SET"); return 1; }
        printf("SET 0x%x = 0x%x (mask 0x%x)\n", r.offset, r.value, r.mask);
    } else {
        fprintf(stderr, "unknown op\n");
        return 1;
    }
    close(fd);
    return 0;
}
