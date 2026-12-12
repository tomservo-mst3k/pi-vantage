#include	"main.h"
#include "nkeys.h"
#include "key_lc.h"
#include	"keyasm.h"
#include "globals.h"
#include "control.h"


#define MAX_KEYS  256

BYTE scancodes[NO_OF_KEYS];
BYTE defcodes[NO_OF_KEYS];
BYTE lowkeys[NO_OF_KEYS+1];
BYTE uikeys[NO_OF_KEYS];
BYTE pulses[MAX_KEYS];
BYTE ptrip[MAX_KEYS];
BYTE activekey[NO_OF_KEYS];
BYTE pforce[MAX_KEYS];


char *keynames[NO_OF_KEYS];


pINPUTS pInputs;

BYTE KeyPressed;


/* The DOS INT 9 keyboard handler is replaced by SDL key events
   (vt_input.c), which update lowkeys[] the same way. */
void replace(void)
{
}

void putback(void)
{
}

void initkey(pINPUTS pIn)
{
   pInputs=pIn;
   memset(lowkeys,0,NO_OF_KEYS+1);
   memset(pulses,0,MAX_KEYS);
   memset(ptrip,0,MAX_KEYS);
   KeyPressed=0;
}

void mutalexlude(pBYTE pInKeys)
{
   int i;
   for(i=0;i<4;i++)
   {
      if(pInKeys[mutekeys[i].key1]==128&&pInKeys[mutekeys[i].key2]==128)
         pInKeys[mutekeys[i].key1]=0;
   }
}

/* ---- r17: 4-way joystick emulation and turn assist ----
   Maze games such as Pac-Man were built for a 4-way stick, which can never
   report two directions at once.  A d-pad (or a keyboard, or an 8-way stick)
   passes through diagonals: rolling from right to up gives right+up for a
   moment, and Pac-Man's code then keeps going right.  As in MAME, when more
   than one direction is held in a 4-way game, only the newest counts.
   Turn assist (setting turnassist, 0-50, 0 = off) keeps a turn for a while
   after it is let go, so a quick tap before a junction still turns - the
   original needs the stick held at the junction, which a d-pad tap easily
   misses.  Only the games below; the key states of the keyboard and joystick
   code are left as they are (a filtered copy is used).  fourwayall turns it
   on for any game (r23, from a game's menu options).

   0.2, for d-pads such as the Gravis GamePad Pro:
   - two directions that arrive in the same frame (a thumb landing on the
     diagonal) count as a turn: the one across the way you were going wins,
     where before Up/Down always beat Left/Right;
   - a thumb rolling back onto the way you were going doesn't cancel a turn
     tapped a moment before; any other direction does;
   - a turn is remembered longer: frames = value * 3 / 5 (20 = 12 frames,
     0.2 s; 50 = half a second), where before it was value * 2 / 5. */
int vt_fourway = 0;      /* 0.2: off by default - an 8-way stick; fourway=yes for the maze games */
int vt_turnassist = 20;  /* r24: 0-50 scale; 0.2: frames = value * 3 / 5 (20 = 12 frames) */
#include "fourway.h"
int vt_fourwayall = 0;   /* r23: 4-way in every game (set per game from the menu) */

static int is_fourway(void)
{
   static int cached = -1;
   int i;
   if (cached < 0) {
      cached = 0;
      for (i = 0; fourway_games[i]; i++) if (!strcmp(pBoard->name, fourway_games[i])) cached = 1;
   }
   return cached;
}

/* directions 0-3 = up, down, left, right: 0/1 and 2/3 share an axis */
#define FW_ACROSS(a, b) ((a) >= 0 && (b) >= 0 && ((a) >> 1) != ((b) >> 1))
static void fourway(pBYTE k)
{
   static long frame;
   static long press_t[2][4], rel_t[2][4];
   static BYTE was[2][4];
   static int travel[2] = { -1, -1 };     /* the last direction passed on */
   static int from[2][4];                 /* the travel direction when each was pressed */
   int p, d, window = (vt_turnassist * 3 + 2) / 5;
   frame++;
   for (p = 0; p < 2; p++) {
      int base = p ? K_PL2_UP : K_PL1_UP;    /* up, down, left, right */
      int cand = -1, tap = -1, out;
      for (d = 0; d < 4; d++) {
         BYTE held = k[base + d] == 128;
         if (held && !was[p][d]) { press_t[p][d] = frame; from[p][d] = travel[p]; }
         if (!held && was[p][d]) rel_t[p][d] = frame;
         was[p][d] = held;
      }
      /* held: the newest counts; two pressed in the same frame - a thumb
         landing on the diagonal - give the one across the way it was going */
      for (d = 0; d < 4; d++) {
         if (!was[p][d]) continue;
         if (cand < 0 || press_t[p][d] > press_t[p][cand]) cand = d;
         else if (press_t[p][d] == press_t[p][cand] && FW_ACROSS(d, from[p][d]) && !FW_ACROSS(cand, from[p][cand])) cand = d;
      }
      /* a thumb rolling back onto the way it came from, while the turn is
         still held, keeps the turn for the assist's time */
      if (cand >= 0 && window > 0 && frame - press_t[p][cand] <= window)
         for (d = 0; d < 4; d++)
            if (was[p][d] && d != cand && from[p][d] == cand && press_t[p][d] < press_t[p][cand] && FW_ACROSS(d, cand)) {
               cand = d;
               break;
            }
      out = cand;
      /* turn assist: the newest direction let go, if it was a change of way */
      for (d = 0; d < 4; d++)
         if (!was[p][d] && press_t[p][d] && (tap < 0 || press_t[p][d] > press_t[p][tap])) tap = d;
      if (tap >= 0 && window > 0 && frame - rel_t[p][tap] <= window && tap != from[p][tap] &&
          /* a one-frame brush of the diagonal while the way on stays held is a slip */
          !(rel_t[p][tap] - press_t[p][tap] <= 1 && from[p][tap] >= 0 && was[p][from[p][tap]] &&
            press_t[p][from[p][tap]] < press_t[p][tap])) {
         int keep = 1;
         for (d = 0; d < 4; d++)              /* only a newer press of another way cancels it */
            if (was[p][d] && d != from[p][tap] && press_t[p][d] >= press_t[p][tap]) keep = 0;
         if (keep) out = tap;
      }
      if (out >= 0) travel[p] = out;
      for (d = 0; d < 4; d++) k[base + d] = (d == out) ? 128 : 0;
   }
}

void readkeys(pBYTE pInKeys)
{
   BYTE fkeys[NO_OF_KEYS + 1];
   int n;
   static BYTE autorep[NO_OF_KEYS];
   static BYTE autorep2[NO_OF_KEYS];
   static BYTE typeamatic[NO_OF_KEYS];
   static BYTE typea[NO_OF_KEYS];
   int pulsed;


   if(!playback)
      escpressed=0;
//non-auto repeating escape
   if(pInKeys[K_ESCAPE])
   {
      if(!autorep[K_ESCAPE])
      {
         escpressed=1;
         autorep[K_ESCAPE]=1;
      }
   }
   else
      autorep[K_ESCAPE]=0;



   n=0;
   if(vt_fourwayall||(vt_fourway&&is_fourway()))
   {
      memcpy(fkeys,pInKeys,NO_OF_KEYS+1);
      fourway(fkeys);
      pInKeys=fkeys;
   }
   if(pBoard->mutex)
      mutalexlude(pInKeys);
//handle in game inputs
   while(pInputs[n].idx!=-1)
   {
//handle pulsed inputs
      activekey[n]=pInputs[n].active;

      pulsed=(pInputs[n].pulse&&pInputs[n].pulse!=KEY_ON_ONLY&&pInputs[n].pulse!=KEY_OFF_ONLY);

      if(pInputs[n].active==128)
      {
         if(pInKeys[pInputs[n].idx]==pInputs[n].active&&pulsed)
         {
            if(pulses[n])
               activekey[n]=!pInputs[n].active;
            else
            {
               ptrip[n]+=1;
               if(ptrip[n]>=pInputs[n].pulse)
               {
                  ptrip[n]=0;
                  pulses[n]=1;
               }
               activekey[n]=pInputs[n].active;
            }
         }
         else
         {
            ptrip[n]=0;
            pulses[n]=0;
         }
      }
      else
      {
         if((pInKeys[pInputs[n].idx]!=pInputs[n].active||pforce[n])&&pulsed)
         {
            if(pInputs[n].pulse>8&&!pforce[n])
               pforce[n]=pInputs[n].pulse;

            if(pulses[n])
            {
               activekey[n]=128;
            }
            else
            {
               ptrip[n]+=1;
               if(ptrip[n]>=pInputs[n].pulse)
               {
                  ptrip[n]=0;
                  pulses[n]=1;
               }
               activekey[n]=pInputs[n].active;
               if(pforce[n])
                  activekey[n]=!pInKeys[pInputs[n].idx];
            }
         }
         else
         {
            ptrip[n]=0;
            pulses[n]=0;
         }
         if(pforce[n])
            pforce[n]--;

      }



      if(pInKeys[pInputs[n].idx]==activekey[n])
      {
         if(pInputs[n].pulse!=KEY_OFF_ONLY)
            pBaseCode[keycodebase][pInputs[n].offset]|=pInputs[n].value;
      }
      else
      {
         if(pInputs[n].pulse!=KEY_ON_ONLY)
            pBaseCode[keycodebase][pInputs[n].offset]&=~pInputs[n].value;
      }

      n++;
   }

//handle ui keys
   for(n=0;n<NO_UI_KEYS;n++)
   {
      if(pInKeys[uiids[n]])
      {
         if(!autorep2[uiids[n]])
         {
            autorep2[uiids[n]]=1;
            uikeys[uiids[n]]=1;
         }
         else
         {
            if(typeamatic[uiids[n]]>TYPEAMATIC_DELAY)
            {
               typea[uiids[n]]+=1;
               if(typea[uiids[n]]>TYPEAMATIC_RATE)
               {
                  uikeys[uiids[n]]=1;
                  typea[uiids[n]]=0;
               }
               typeamatic[uiids[n]]=32;
            }
            else
            {
               typeamatic[uiids[n]]+=1;
               uikeys[uiids[n]]=0;
            }
         }
      }
      else
      {
         autorep2[uiids[n]]=0;
         uikeys[uiids[n]]=0;
         typeamatic[uiids[n]]=0;
         typea[uiids[n]]=0;

      }
   }
}

void getcfgcodes(void)
{
   int n,i;
   FILE *fKeys;
   static char buffer[256];
//set to default
	for(n=0;n<NO_OF_KEYS;n++)
   {
      scancodes[n]=sdef[n].nDefault;
      defcodes[n]=sdef[n].nDefault;
      keynames[n]=sdef[n].szIdent;
   }
//try to open up default keyboard file
   fKeys=fopen("keys/default.key","rb");
   if(fKeys)
   {
      fread(scancodes,1,NO_OF_KEYS,fKeys);
      memcpy(defcodes,scancodes,NO_OF_KEYS);
      fclose(fKeys);
   }
//then get keys for this game
   sprintf(buffer,"keys/%s.key",pBoard->name);
   fKeys=fopen(buffer,"rb");
   if(fKeys)
   {
      fread(scancodes,1,NO_OF_KEYS,fKeys);
      fclose(fKeys);
      GameHasSetKeys=TRUE;
   }
   getdefjoy();
}


//save default key settings
void savedefkeys(void)
{
   FILE *fDefKeys;
   fDefKeys=fopen("keys/default.key","wb");
   if(fDefKeys)
   {
      fwrite(defcodes,1,NO_OF_KEYS,fDefKeys);
      fclose(fDefKeys);
   }
   savedefjoy();
}
//save key settings for this game
void savegamekeys(void)
{
   FILE *fGameKeys;
   char buffer[256];

   if(GameHasSetKeys)
   {
      sprintf(buffer,"keys/%s.key",pBoard->name);
      fGameKeys=fopen(buffer,"wb");
      if(fGameKeys)
      {
         fwrite(scancodes,1,NO_OF_KEYS,fGameKeys);
         fclose(fGameKeys);
      }
   }
   savegamejoy();
}

char *scantoname(int scan)
{
   if(scan<89)
      return scannames[scan];
   else
      return scannames[0];
}

