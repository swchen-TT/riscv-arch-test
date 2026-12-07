/* Set these to match the DUT memory map and hart count. */
RAM_ORIGIN = 0x80000000;
RAM_LENGTH = 0x80000000;
TEST_BASE = RAM_ORIGIN;
/* The T-SEE region comes from tsee: in test_config.yaml (CTP "T-SEE Region"). Without one, the
   test starts at TEST_BASE. */
PROVIDE(TSEE_BASE = TEST_BASE);
PROVIDE(TSEE_SIZE = 0);
NUM_HARTS = 1;

/* Most users should not need to modify anything below this line. */
STACK_SIZE = 0x20000;

OUTPUT_ARCH( "riscv" )
ENTRY(tsee_entry_point)

MEMORY
{
  ram (rwx) : ORIGIN = RAM_ORIGIN, LENGTH = RAM_LENGTH
}

PROVIDE(__stack_size = STACK_SIZE);
PROVIDE(__num_harts = NUM_HARTS);

SECTIONS
{
  ASSERT(TEST_BASE >= ORIGIN(ram) && TEST_BASE < ORIGIN(ram) + LENGTH(ram), "TEST_BASE is outside RAM; update TEST_BASE and RAM_ORIGIN/RAM_LENGTH in link.ld, and the matching memory.regions entry in sail.json")

  .text.init   TSEE_BASE : { *(.text.init) } > ram
  .tsee . : { *(.text.tsee) *(.text.tsee.*) *(.data.tsee) *(.data.tsee.*) } > ram
  ASSERT(TSEE_SIZE == 0 || . <= TSEE_BASE + TSEE_SIZE, "The T-SEE does not fit in TSEE_SIZE; increase tsee.size in test_config.yaml")
  .text.rvtest MAX(., TSEE_BASE + TSEE_SIZE) : { *(.text.rvtest) *(.text.rvtest.*) } > ram

  . = ALIGN(0x4000);
  .rodata . : { *(.rodata) *(.rodata.*) *(.srodata) *(.srodata.*) } > ram
  .data   . : { *(.data) *(.data.*) *(.sdata) *(.sdata.*) } > ram

  . = ALIGN(16);
  .bss . : {
    __bss_start = .;
    *(.sbss) *(.sbss.*) *(.bss) *(.bss.*) *(COMMON)
    . = ALIGN(16);
    __bss_end = .;
  } > ram

  . = ALIGN(16);
  __stack_bottom = .;
  . += __stack_size * __num_harts;
  __stack_top = .;

  . = ALIGN(0x1000);
  .text.rvmodel . : { *(.text.rvmodel) *(.text.rvmodel.*) *(.text) *(.text.*) } > ram

  . = ALIGN(0x1000);
  _end = .;

  ASSERT(_end <= ORIGIN(ram) + LENGTH(ram), "ACT ELF exceeds RAM; increase RAM_LENGTH in link.ld and the matching memory.regions size in sail.json")
}
