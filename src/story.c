/* Story: intro, briefings, controls, endings. */
#pragma bank 6
#include "ui.h"
void record_win(void) BANKED;

void intro_screen(void) BANKED {
  u_open(MUS_TITLE); u_pic(PIC_INTRO, 0, 0, 0, 0); screen_on();
  u_type(1, 10, 18, "YEAR 2188.\n" NAME_BASE ", A DEEP DRILL RESEARCH STATION, HAS STOPPED ANSWERING."); u_wait(17); if (link_lost) return; u_wipe(10, 8);
  u_type(1, 10, 18, "ITS LAST MESSAGE WAS NINE SECONDS OF SCREAMING AND ONE WORD:\nHIVE."); u_wait(17); if (link_lost) return; u_wipe(10, 8);
  u_type(1, 10, 18, "TWO MARINES ARE CLOSE ENOUGH TO MATTER. BRING THE CREW HOME. FIND WHAT STARTED IT."); u_wait(17);
}
static const char nm[7][16] = { "LANDING BAY", "RESEARCH LABS", "THE FOUNDRY", "THE CAVERNS", "REACTOR CORE", "THE NEST", "HIVE HEART" };
const char *area_name_get(u8 a) NONBANKED { static char b[16]; copy_far(6, nm[a], b, 16); return b; }
static const char *const br[7] = {
  "DOORS SEAL UNTIL A ROOM IS CLEAN. FIND THE KEYCARD, THEN HOLD THE AIRLOCK UNTIL I CUT IT OPEN.",
  "THEY KEPT THESE THINGS IN TANKS. THE SECURITY WALKER IS STILL ONLINE, AND IT WON'T ASK FOR ID.",
  "THE CREW MADE A STAND HERE. SOMETHING HUNTED THEM IN PAIRS. STAY OFF THE HOT PLATES.",
  "THE DRILL LOGS END HERE. THEY BROKE INTO TUNNELS NOBODY DUG. WATCH IT: THE ROCK IS MOVING.",
  "SOMEONE IS FEEDING POWER DOWN TO THE NEST. BREAK THE WARDEN'S SHIELDS, THEN HIT THE CORE.",
  "SO THIS IS WHERE THE CREW WENT. BURN EVERY POD. SHE LAYS THEM AS FAST AS YOU CAN SHOOT.",
  "THE QUEEN IS ONLY A SHELL. THE COMPANY DUG UP WHAT IS INSIDE HER. THAT IS THE SOURCE. END IT." };
void brief_screen(void) BANKED {
  u8 w = p_char[me] ^ 1, i;
  u_open(255); SCY_REG = 253; u_text(1, 0, "AREA", P_AMBER); u_num(6, 0, area+1, 1); u_attr(6, 0, 1, P_AMBER); u_text(1, 1, nm[area], P_TEXT);
  u_pic(w ? PIC_QUILL : PIC_BRANDT, 1, 3, 0, 0);
  u_text(9, 3, w ? NAME_P2_FIRST : NAME_P1_FIRST, P_TEXT); u_text(9, 4, w ? NAME_P2_LAST : NAME_P1_LAST, P_TEXT); u_text(9, 5, "ON RADIO", P_AMBER);
  for (i = 0; i < 7; i++) u_tile(9+i, 8, i < area ? T_PIP1 : i == area ? T_M_HERE : T_PIP0); u_attr(9, 8, 7, P_AMBER); u_text(9, 7, "DEPTH", P_TEXT);
  screen_on(); u_type(1, 11, 18, br[area]); u_wait(17);
}
/* lines starting with '#' are headings; the rest is indented by one (19 characters at most) */
static void lines(u8 y, const char *s) {
  char b[21]; u8 n;
  while (*s) { for (n = 0; *s && *s != '\n'; ) b[n++] = *s++; b[n] = 0; if (*s) s++; if (*b == '#') u_text(0, y, b+1, P_AMBER); else if (n) u_text(1, y, b, P_TEXT); y++; }
}
void howto_screen(void) BANKED {
  u_open(255); SCY_REG = 253; u_mid(0, "WALK ONE WAY,", P_AMBER); u_mid(1, "SHOOT ANOTHER", P_AMBER);
  lines(3, "#D-PAD\nRUN. NEVER MOVES\nTHE GUN.\n\n#HOLD B\nTHE GUN TRACKS THE\nCLOSEST THREAT. LET\nGO AND PRESS AGAIN:\nNEXT TARGET.\n\n#HOLD A + D-PAD\nAIM BY HAND, STILL\nRUNNING. YOUR SHOTS\nPIERCE, HIT HARDER.");
  screen_on(); u_wait(17); if (link_lost) return;
  u_open(255); SCY_REG = 253; u_mid(0, "STAY ALIVE", P_AMBER);
  lines(2, "#TAP A, RUNNING\nROLL. NOTHING CAN\nHURT YOU. ROLL AT\nTHE LAST MOMENT AND\nTIME SLOWS DOWN.\n\n#TAP A, STANDING\nGRENADE. SELECT\nTHROWS ANY TIME.\n\n#START\nMAP. FIND THE KEY,\nTHEN THE BOSS.");
  screen_on(); u_wait(17); if (link_lost) return;
  u_open(255); SCY_REG = 253; u_mid(0, "KILL WITH STYLE", P_AMBER);
  lines(2, "#ON ITS KNEES?\nHOLD B, RUN AT IT.\nTHE KNIFE PAYS BACK\nYOUR AMMO.\n#PLATED IN FRONT?\nGET BEHIND IT, OR\nAIM BY HAND.\n#BOSS GLOWING?\nIT IS STUCK. GO IN\nWITH THE KNIFE.\n#MIX IT UP\nGUN, KNIFE, BLAST:\nCHAINS UP TO X8.");
  screen_on(); u_wait(17);
}
static void page(const char *s) { u_wipe(10, 8); u_type(1, 10, 18, s); u_wait(17); }
void ending_screen(u8 good) BANKED {
  u8 first = !sv.unlocked; u16 t; ending = good ? 2 : 1;
  if (gmode == MODE_BOSSRUSH) {
    u_open(MUS_END); u_mid(2, "BOSS RUSH CLEARED", P_AMBER); t = frames16/60; u_text(4, 6, "TIME", P_TEXT); u_num(11, 6, t/60, 2); u_tile(13, 6, ':'-32); u_num(14, 6, t%60, 2);
    if (!sv.best_rush || frames16 < sv.best_rush) { sv.best_rush = frames16; save_store(); u_mid(9, "NEW RECORD!", P_AMBER); }
    u_mid(13, "NOTHING LEFT TO KILL", P_TEXT); screen_on(); u_wait(16); return;
  }
  u_open(MUS_END); u_pic(good ? PIC_ENDGOOD : PIC_ENDBAD, 0, 0, 0, 0); screen_on();
  if (good) {
    page("THE SOURCE IS DEAD, AND THE HIVE DIES WITH IT. " NAME_BASE " BURNS BELOW."); if (link_lost) return;
    page("THE SURVIVORS CARRY THE DRILL LOGS. THE COMPANY WOKE THE HIVE ON PURPOSE."); if (link_lost) return;
    page("BY MORNING EVERY WORLD WILL KNOW.\n\n  THE TRUE ENDING"); if (link_lost) return; sv.true_done = 1;
  } else {
    page("THE SOURCE IS DEAD. TOO FEW CAME BACK TO SAY WHAT IT WAS."); if (link_lost) return;
    page("THE COMPANY SEALED THE FILES AND SENT A NEW CREW.\nSOMETHING WAS WAITING FOR THEM."); if (link_lost) return;
    page("THE TRUTH NEEDS 13 SURVIVORS AND NO CONTINUES."); if (link_lost) return;
  }
  sv.unlocked = 1; if (diff) sv.hard_done = 1; save_store();
  u_open(255); u_mid(1, "MISSION COMPLETE", P_AMBER); u_text(2, 4, "SCORE", P_TEXT); u_num(11, 4, p_score[me], 7); u_text(2, 5, "SAVED", P_TEXT); u_num(13, 5, saved, 2); u_tile(15, 5, '/'-32); u_num(16, 5, saved_total, 2); u_text(2, 6, "KILLS", P_TEXT); u_num(15, 6, kills > 999 ? 999 : kills, 3);
  record_win(); if (first) { u_mid(11, "INFINITE AND", P_AMBER); u_mid(12, "BOSS RUSH UNLOCKED", P_AMBER); } u_mid(15, "THANKS FOR PLAYING", P_TEXT); screen_on(); u_wait(17);
}
