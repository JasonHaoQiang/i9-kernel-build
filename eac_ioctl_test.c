/*
 * eac_ioctl_test.c - read/write MT6572 analog audio / AFE regs via /dev/eac.
 * Usage:
 *   eac_test get  <off_hex>                       read PMIC/ANA reg
 *   eac_test set  <off_hex> <val_hex> <mask_hex>  write PMIC/ANA reg
 *   eac_test aget <off_hex>                       read AFE reg
 *   eac_test aset <off_hex> <val_hex> <mask_hex>  write AFE reg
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
        fprintf(stderr, "usage: %s get|set|aget|aset <off_hex> [val_hex mask_hex]\n", argv[0]);
        return 1;
    }
    int fd = open("/dev/eac", O_RDWR);
    if (fd < 0) { perror("open /dev/eac"); return 1; }
    Register_Control r;
    memset(&r, 0, sizeof(r));
    r.offset = (unsigned int)strtoul(argv[2], NULL, 16);
    const char *op = argv[1];
    int is_afe = (op[0] == 'a');
    const char *base = is_afe ? op + 1 : op;

    if (!strcmp(base, "get")) {
        r.mask = 0xffffffffu;
        if (ioctl(fd, is_afe ? GET_AUDSYS_REG : GET_ANAAFE_REG, &r) < 0) {
            perror("ioctl GET"); return 1;
        }
        printf("%s REG 0x%x = 0x%x\n", is_afe ? "AFE" : "ANA", r.offset, r.value);
    } else if (!strcmp(base, "set")) {
        if (argc < 5) { fprintf(stderr, "set needs val and mask\n"); return 1; }
        unsigned int val = (unsigned int)strtoul(argv[3], NULL, 16);
        unsigned int mask = (unsigned int)strtoul(argv[4], NULL, 16);
        r.value = val;
        r.mask  = mask;
        if (ioctl(fd, is_afe ? SET_AUDSYS_REG : SET_ANAAFE_REG, &r) < 0) {
            perror("ioctl SET"); return 1;
        }
        memset(&r, 0, sizeof(r));
        r.offset = (unsigned int)strtoul(argv[2], NULL, 16);
        r.mask = 0xffffffffu;
        ioctl(fd, is_afe ? GET_AUDSYS_REG : GET_ANAAFE_REG, &r);
        printf("%s SET 0x%x = 0x%x (mask 0x%x) -> readback 0x%x\n",
               is_afe ? "AFE" : "ANA", r.offset, val, mask, r.value);
    } else {
        fprintf(stderr, "unknown op\n");
        return 1;
    }
    close(fd);
    return 0;
}
