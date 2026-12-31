/**
 * cd-player
 *
 * To the extent possible under law, the person who associated CC0 with
 * cd-player has waived all copyright and related or neighboring rights
 * to cd-player.
 *
 * You should have received a copy of the CC0 legalcode along with this
 * work.  If not, see <http://creativecommons.org/publicdomain/zero/1.0/>.
 */

// A CD program that plays the first audio track of its disc again and
// again. The backdrop is green while the drive plays, and red if the disc has
// no audio track. Add an audio track with: pce-mkcd --cue cd-player.cue
// --audio music.wav cd-player.iso cd-player.iso.elf

#include <pce-cd.h>
#include <pce.h>

/**
 * Set the backdrop color.
 *
 * @param color The color in the VCE format (GGGRRRBBB).
 */
static void set_backdrop(uint16_t color) {
  *IO_VCE_COLOR_INDEX = 0x100;
  *IO_VCE_COLOR_DATA = color;
}

int main(void) {
  static pce_cdb_toc_data_t toc;
  static const pce_sector_t none = {0};
  pce_sector_t track = {0};

  pce_cdb_vdc_irq_vblank_enable();

  // Find the first audio track. Track numbers are in BCD.
  pce_cdb_cd_read_toc_track_count(&toc);
  uint8_t last = pce_cdb_bcd_to_bin(toc.track_end);
  for (uint8_t i = pce_cdb_bcd_to_bin(toc.track); i <= last; i++) {
    uint8_t bcd = pce_cdb_bin_to_bcd(i);
    if (pce_cdb_cd_read_toc_track_time(&toc, bcd) == PCE_CDB_SUCCESS &&
        !(toc.control & 0x04)) {
      track.hi = bcd;
      break;
    }
  }

  if (!track.hi) {
    set_backdrop(0x038); // Red: no audio track.
  } else if (pce_cdb_cdda_play(PCE_CDB_LOCATION_TYPE_TRACK, track,
                               PCE_CDB_LOCATION_TYPE_UNTIL_END, none,
                               PCE_CDB_CDDA_PLAY_REPEAT) == PCE_CDB_SUCCESS) {
    set_backdrop(0x1c0); // Green: the drive plays.
  } else {
    set_backdrop(0x1f8); // Yellow: the drive did not start.
  }

  while (1)
    pce_cdb_wait_vblank();
}
