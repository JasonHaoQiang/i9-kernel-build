#ifndef AUD_IOCTL_H
#define AUD_IOCTL_H
/* Minimal mirror of AudDrv_ioctl.h essentials (MT6572 legacy auddrv) */
#include <sys/ioctl.h>
typedef unsigned int uint32;

typedef struct {
    uint32 offset;
    uint32 value;
    uint32 mask;
} Register_Control;

#define AUD_DRV_IOC_MAGIC 'C'
#define SET_AUDSYS_REG  _IOWR(AUD_DRV_IOC_MAGIC, 0x00, Register_Control*)
#define GET_AUDSYS_REG  _IOWR(AUD_DRV_IOC_MAGIC, 0x01, Register_Control*)
#define SET_ANAAFE_REG  _IOWR(AUD_DRV_IOC_MAGIC, 0x02, Register_Control*)
#define GET_ANAAFE_REG  _IOWR(AUD_DRV_IOC_MAGIC, 0x03, Register_Control*)
#endif
