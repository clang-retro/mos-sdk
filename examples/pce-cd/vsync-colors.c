/**
 * vsync-colors
 *
 * To the extent possible under law, the person who associated CC0 with
 * vsync-colors has waived all copyright and related or neighboring rights
 * to vsync-colors.
 *
 * You should have received a copy of the CC0 legalcode along with this
 * work.  If not, see <http://creativecommons.org/publicdomain/zero/1.0/>.
 */

// A CD program that changes the backdrop color on each frame. It uses the
// System Card BIOS to wait for the vertical blank.

#include <pce-cd.h>
#include <pce.h>

int main(void) {
  uint16_t ticks = 0;

  pce_cdb_vdc_irq_vblank_enable();
  while (1) {
    pce_cdb_wait_vblank();
    ticks++;
    *IO_VCE_COLOR_INDEX = 0x100;
    *IO_VCE_COLOR_DATA = ticks >> 3;
  }
}
