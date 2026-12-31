/*
 * Test of CD audio on the pce-cd target. tests/pce-cd/run-tests.sh puts an
 * audio track after the data track and boots the disc in MAME.
 *
 * The test writes "TestPass" or "TestFail" to RAM at $3F00. On a failure,
 * the byte at $3F08 is the number of the first check that failed.
 */

#include <pce-cd.h>
#include <pce.h>
#include <string.h>

#define RESULT ((volatile char *)0x3F00)

static uint8_t check_number;

/**
 * Record the result of one check. Stop at the first failure.
 *
 * @param ok true if the check passed.
 */
static void check(bool ok) {
  check_number++;
  if (!ok) {
    RESULT[8] = check_number;
    memcpy((char *)RESULT, "TestFail", 8);
    for (;;)
      ;
  }
}

/**
 * Wait for a number of frames.
 *
 * @param frames The number of vertical blanks to wait for.
 */
static void wait_frames(uint8_t frames) {
  while (frames--)
    pce_cdb_wait_vblank();
}

int main(void) {
  pce_cdb_toc_data_t toc;
  pce_cdb_subq_data_t subq;
  pce_sector_t track2 = {.hi = 0x02, .md = 0, .lo = 0};
  pce_sector_t none = {.hi = 0, .md = 0, .lo = 0};

  /* 1-2: track 1 is the data track and track 2 is an audio track. */
  check(pce_cdb_cd_read_toc_track_count(&toc) == PCE_CDB_SUCCESS &&
        toc.track == 0x01 && toc.track_end == 0x02);
  check(pce_cdb_cd_read_toc_track_time(&toc, 0x02) == PCE_CDB_SUCCESS &&
        !(toc.control & 0x04));

  /* 3: play track 2 to the end of the disc, again and again. */
  check(pce_cdb_cdda_play(PCE_CDB_LOCATION_TYPE_TRACK, track2,
                          PCE_CDB_LOCATION_TYPE_UNTIL_END, none,
                          PCE_CDB_CDDA_PLAY_REPEAT) == PCE_CDB_SUCCESS);

  /* 4: after half a second, the drive plays track 2. */
  wait_frames(30);
  check(pce_cdb_cdda_read_subcode_q(&subq) == PCE_CDB_SUCCESS &&
        subq.status == 0 && subq.track == 0x02);

  /* 5-6: pause; the drive then says that it is paused. */
  check(pce_cdb_cdda_pause() == PCE_CDB_SUCCESS);
  check(pce_cdb_cdda_read_subcode_q(&subq) == PCE_CDB_SUCCESS &&
        subq.status == 2);

  memcpy((char *)RESULT, "TestPass", 8);
  for (;;)
    pce_cdb_wait_vblank();
}
