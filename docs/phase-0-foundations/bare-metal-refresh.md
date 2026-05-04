# Bare-Metal Refresh

This note refreshes the Cortex-M concepts that sit underneath RTOS work:
NVIC behavior, linker scripts, startup code, and how they connect.

## NVIC

NVIC means Nested Vectored Interrupt Controller. It is the interrupt controller
built into ARM Cortex-M cores.

The NVIC decides:

- Which interrupt runs.
- Which interrupt can preempt another.
- Where the CPU jumps when an interrupt happens.
- How interrupt priorities are handled.

On Cortex-M, interrupts are vectored. Each interrupt has a fixed entry in the
vector table. When an interrupt fires, the CPU looks up the handler address in
the vector table and jumps there.

Example handlers:

```c
void SysTick_Handler(void);
void USART1_IRQHandler(void);
void EXTI0_IRQHandler(void);
```

Important NVIC ideas:

- IRQ number: hardware interrupt identity.
- Enable/disable: the NVIC can turn individual interrupts on or off.
- Pending bit: the interrupt has occurred but has not run yet.
- Priority: lower numeric priority usually means higher urgency on Cortex-M.
- Preemption: a higher-priority interrupt can interrupt a lower-priority handler.
- SysTick: a core timer often used as the RTOS tick source.

In an RTOS, the NVIC is central because the kernel uses interrupts for system
ticks, context switching, peripheral events, critical sections, and ISR-safe API
rules.

Common RTOS-related exception handlers:

```c
void SysTick_Handler(void); /* periodic tick */
void PendSV_Handler(void);  /* context switch */
void SVC_Handler(void);     /* supervisor call / kernel entry */
```

Usually:

- SysTick triggers time updates.
- PendSV performs context switching.
- SVC starts the first task or enters a privileged kernel service.

## Basic Linker Concepts

The linker decides where code and data live in memory.

The compiler produces object files such as:

```text
main.o
startup.o
tasks.o
```

The linker combines them into the final firmware image, often an ELF, BIN, or
HEX file.

A linker script describes the memory map:

```ld
MEMORY
{
  FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 512K
  RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
}
```

Typical sections:

```text
.isr_vector -> vector table, usually at the start of Flash
.text       -> program code, stored in Flash
.rodata     -> constants, stored in Flash
.data       -> initialized global/static variables, copied from Flash to RAM
.bss        -> zero-initialized globals/statics, placed in RAM
.stack      -> stack memory
.heap       -> dynamic allocation area, if used
```

Examples:

```c
int a = 5;        /* .data */
int b;            /* .bss */
const int c = 10; /* .rodata */
void foo(void) {} /* .text */
```

Common linker-provided symbols:

```c
extern uint32_t _sidata; /* source address of .data in Flash */
extern uint32_t _sdata;  /* start of .data in RAM */
extern uint32_t _edata;  /* end of .data in RAM */
extern uint32_t _sbss;   /* start of .bss */
extern uint32_t _ebss;   /* end of .bss */
extern uint32_t _estack; /* initial stack pointer */
```

Startup code uses these symbols before `main()` runs.

## Example Linker Script

```ld
MEMORY
{
  FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 512K
  RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
}

_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
  .isr_vector :
  {
    KEEP(*(.isr_vector))
  } > FLASH

  .text :
  {
    *(.text*)
    *(.rodata*)
  } > FLASH

  _sidata = LOADADDR(.data);

  .data :
  {
    _sdata = .;
    *(.data*)
    _edata = .;
  } > RAM AT > FLASH

  .bss :
  {
    _sbss = .;
    *(.bss*)
    *(COMMON)
    _ebss = .;
  } > RAM
}
```

Important meaning:

```text
FLASH starts at 0x08000000
RAM starts at 0x20000000

.isr_vector -> vector table, kept at the start of Flash
.text       -> code
.rodata     -> constants
.data       -> initialized globals, copied from Flash to RAM
.bss        -> zero-initialized globals, cleared in RAM
_estack     -> initial stack pointer
```

## Startup Code

Startup code is the first software that runs after reset.

Before `main()` executes, the CPU needs:

1. Initial stack pointer.
2. Reset handler address.
3. Vector table.
4. `.data` copied from Flash to RAM.
5. `.bss` cleared to zero.
6. Clock/system setup.
7. C runtime initialized.
8. `main()` called.

Simplified startup code:

```c
#include <stdint.h>

extern uint32_t _estack;
extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;

int main(void);

void Reset_Handler(void);
void Default_Handler(void);

void NMI_Handler(void)       __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)   __attribute__((weak, alias("Default_Handler")));

__attribute__((section(".isr_vector")))
const void *vector_table[] = {
    &_estack,
    Reset_Handler,
    NMI_Handler,
    HardFault_Handler,

    0, 0, 0, 0, 0, 0, 0,

    0,                 /* SVC_Handler would be here */
    0, 0,
    0,                 /* PendSV_Handler would be here */
    SysTick_Handler
};

void Reset_Handler(void)
{
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;

    while (dst < &_edata) {
        *dst++ = *src++;
    }

    dst = &_sbss;

    while (dst < &_ebss) {
        *dst++ = 0;
    }

    main();

    while (1) {
    }
}

void Default_Handler(void)
{
    while (1) {
    }
}
```

Why `.data` must be copied:

```c
int counter = 42;
```

The value `42` is stored in Flash in the firmware image, but `counter` must live
in RAM at runtime because it can change.

Why `.bss` must be cleared:

```c
int flag;
```

C guarantees this starts as zero. Hardware does not do that automatically, so
startup code clears it.

## NVIC Usage Example

Raw register style:

```c
#define NVIC_ISER0   (*(volatile uint32_t *)0xE000E100)
#define NVIC_IPR_BASE ((volatile uint8_t *)0xE000E400)

#define USART1_IRQn 37

int main(void)
{
    NVIC_IPR_BASE[USART1_IRQn] = 5 << 4;
    NVIC_ISER0 = 1 << (USART1_IRQn % 32);

    while (1) {
    }
}

void USART1_IRQHandler(void)
{
    /* Handle USART1 interrupt. */
}
```

In real STM32 code, CMSIS helpers are preferred:

```c
NVIC_SetPriority(USART1_IRQn, 5);
NVIC_EnableIRQ(USART1_IRQn);
```

## How They Connect

At reset:

```text
CPU reads vector table
       |
       v
loads initial stack pointer
       |
       v
jumps to Reset_Handler
       |
       v
startup initializes memory
       |
       v
calls main()
       |
       v
app configures peripherals and NVIC
       |
       v
interrupts occur
       |
       v
NVIC dispatches handlers from the vector table
```

For an RTOS:

```text
main()
  |
  v
create tasks
  |
  v
start scheduler
  |
  v
SVC, PendSV, and SysTick become central
  |
  v
NVIC priorities must be configured correctly
```

The main mental model:

```text
Linker script decides where things live.
Startup code prepares those things before C runs.
Vector table tells the CPU where handlers are.
NVIC manages interrupt execution after the system is alive.
```

