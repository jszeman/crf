#include "stdint.h"
#include "stdbool.h"

void cpu_c28x_enable_interrupts(void)
{}

void cpu_c28x_disable_interrupts(void)
{}

typedef volatile uint16_t atomic_uint16_t;
typedef volatile int16_t atomic_int16_t;
  /* atomic_compare_exchange_u16:
   * Atomically compares the contents of memory pointed to by obj with the
   * contents of memory pointed to by expected, and if those are bitwise equal,
   * replaces the former with desired (performs read-modify-write operation).
   * Otherwise, loads the actual contents of memory pointed to by obj into
   * *expected (performs load operation).
   */
bool atomic_compare_exchange_u16(atomic_uint16_t *obj, uint16_t *expected, uint16_t desired)
{
  cpu_c28x_disable_interrupts();

  if(*obj == *expected)
  {
      *obj = desired;
      cpu_c28x_enable_interrupts();
      return true;
  }
  else
  {
      *expected = *obj;
      cpu_c28x_enable_interrupts();
      return false;
  }

}

typedef volatile uint32_t atomic_uint32_t;

bool atomic_compare_exchange_u32(atomic_uint32_t *obj, uint32_t *expected, uint32_t desired)
{
  cpu_c28x_disable_interrupts();

  if(*obj == *expected)
  {
      *obj = desired;
      cpu_c28x_enable_interrupts();
      return true;
  }
  else
  {
      *expected = *obj;
      cpu_c28x_enable_interrupts();
      return false;
  }
}

  /* atomic_fetch_add_u16:
   * Atomically replaces the value pointed by obj with the result of addition of
   * value to the old value of obj, and returns the value obj held previously.
   * The operation is read-modify-write operation.
   */
uint16_t atomic_fetch_add_u16(atomic_uint16_t *obj, uint16_t value)
{
    uint16_t tmp;

    /* The read must be inside the critical section too: an interrupt
     * between reading and disabling could do its own fetch_add, and both
     * callers would get the same old value (two crf_queue_put calls writing
     * the same slot).
     */
    cpu_c28x_disable_interrupts();

    tmp = *obj;
    *obj = tmp + value;

    cpu_c28x_enable_interrupts();

    return tmp;
}