// The VITAL EX version: the Renamon EX, Agnimon EX and Wolfmon EX trees of the
// Vital Bracelet DM, minus what other versions already have. Pins the
// version-only branches -- the Wolfmon tree starts from Ver.1's Botamon and
// runs through Ver.5's Gizamon, and those versions must not notice -- plus the
// Renamon line and the Jogress Mega's own route. Found by NAME.
#include "Arduino.h"
#include "Preferences.h"
#include "pet.h"
#include "dex.h"
#include "noart.h"
#include <cstdio>
#include <cstring>
#ifndef TAMA_NATIVE_TEST
uint32_t g_seed = 274;
FakeSerial Serial; FakeESP ESP; FakeWire Wire;
volatile int g_touchX=0, g_touchY=0; volatile bool g_touchDown=false;
bool wasPressed=false;
uint32_t millis(){ return 0; }
void FakeESP::restart(){ exit(0); }
int FakeSerial::available(){ return 0; }
String FakeSerial::readStringUntil(char){ return String(""); }
void sfxPlay(uint8_t){}
#endif

static int bad=0;
static void ck(bool ok,const char*w){ printf("%s  %s\n",ok?"PASS":"FAIL",w); if(!ok)bad++; }

static int16_t dexOf(const char *name) {
  for (int16_t d = 1; d <= DEX_COUNT; d++) if (!strcmp(DEX_TBL[d].name, name)) return d;
  printf("      no Digimon called %s\n", name);
  return 0;
}

static Pet *fresh(int16_t dex, uint8_t lvl, uint8_t region) {
  static Pet p;
  p.begin();
  p.region = region;
  p.dbgHatchAs(dex, false);
  p.ageMinutes = (uint32_t)(lvl - 1) * MINUTES_PER_LEVEL;
  p.fullness = p.joy = p.energy = p.hygiene = 100;
  p.careMistakes = 0; p.wins = 0;
  p.trAtk = p.trDef = p.trSpe = 0;
  return &p;
}
static void win(Pet *p) { for (int i = 0; i < p->winsNeeded(); i++) p->addWin(); }

int main(){
  gRegionArt = 0xFFFF;

  int ex = -1, v1 = -1;
  for (int r = 0; r < REGION_COUNT; r++) {
    if (!strcmp(REGIONS[r].name, "VITAL EX")) ex = r;
    if (!strcmp(REGIONS[r].name, "VER.1")) v1 = r;
  }
  ck(ex >= 0 && ex != REGION_ALL && v1 >= 0, "there is a VITAL EX version");
  if (ex < 0) { printf("FAILURES\n"); return 1; }
  const RegionInfo &rg = REGIONS[ex];
  ck(rg.hi - rg.lo + 1 == 47, "it holds the 47 Digimon of its three trees no other version has");
  bool drawable = true;
  for (int16_t d = rg.lo; d <= rg.hi; d++) if (!speciesHasArt(d)) drawable = false;
  ck(drawable, "every one has a sprite");
  bool hatch = rg.starterCount == 3;
  for (uint8_t i = 0; i < rg.starterCount; i++) if (DEX_TBL[rg.starters[i]].stage != 0) hatch = false;
  ck(hatch && regionHatchable(ex), "three Digi-Eggs, all of them Baby I");

  // no duplicates: no EX Digimon shares a name with one already in the game
  {
    bool unique = true;
    for (int16_t a = 1; a <= DEX_COUNT; a++)
      for (int16_t b = a + 1; b <= DEX_COUNT; b++)
        if (!strcmp(DEX_TBL[a].name, DEX_TBL[b].name)) unique = false;
    ck(unique, "every Digimon name appears once in the whole dex");
  }

  int v5 = -1;
  for (int r = 0; r < REGION_COUNT; r++) if (!strcmp(REGIONS[r].name, "VER.5")) v5 = r;
  const int16_t bota = dexOf("BOTAMON"), koro = dexOf("KOROMON"), wanya = dexOf("WANYAMON"),
    giza = dexOf("GIZAMON"), rena = dexOf("RENAMON"), kyubi = dexOf("KYUBIMON"),
    tao = dexOf("TAOMON"), sakuya = dexOf("SAKUYAMON"), sakuyax = dexOf("SAKUYAMON X"),
    moku = dexOf("MOKUMON"), agni = dexOf("AGNIMON"), susanoo = dexOf("SUSANOOMON"),
    strabi = dexOf("STRABIMON"), wolf = dexOf("WOLFMON");

  // THE point of the version-only branches: the other versions are untouched
  {
    Pet *p = fresh(bota, 2, v1);
    ck(p->digiTarget() == koro, "in VER.1 a BOTAMON still becomes KOROMON");
    p = fresh(bota, 2, REGION_ALL);
    ck(p->digiTarget() == koro, "and in the mixed ALL pool too");
    p = fresh(bota, 2, ex);
    ck(p->digiTarget() == wanya, "while in VITAL EX the Wolfmon tree applies: WANYAMON");
    ck(DEX_TBL[bota].evolvesTo == koro, "and BOTAMON's own entry still points at KOROMON");
    Pet *q = fresh(giza, 25, v5);
    int16_t v5champ = q->digiTarget();
    q = fresh(giza, 25, ex);
    int16_t exchamp = q->digiTarget();
    ck(v5champ && exchamp && v5champ != exchamp &&
       exchamp >= rg.lo && exchamp <= rg.hi && !(v5champ >= rg.lo && v5champ <= rg.hi),
       "GIZAMON grows up the Ver.5 way in VER.5 and the Wolfmon EX way in VITAL EX");
  }

  // the Wolfmon and Agnimon lines start where they should
  {
    Pet *p = fresh(wanya, 7, ex);
    ck(p->digiTarget() == strabi, "a well kept WANYAMON becomes STRABIMON");
    p = fresh(strabi, 25, ex); p->trAtk = 30; p->trDef = 15;
    ck(p->digiTarget() == wolf, "a well raised, trained STRABIMON becomes WOLFMON");
    p = fresh(moku, 2, ex);
    int16_t b2 = p->digiTarget();
    Pet *q = fresh(b2, 7, ex);
    int16_t rk = q->digiTarget();
    Pet *r = fresh(rk, 25, ex); r->trAtk = 30; r->trDef = 15;
    ck(b2 && rk && r->digiTarget() == agni, "MOKUMON's line leads to AGNIMON");
  }

  // the Renamon line, start to end
  {
    Pet *p = fresh(rena, 25, ex); p->trAtk = 30; p->trDef = 15;
    ck(p->digiTarget() == kyubi, "a well raised, trained RENAMON becomes KYUBIMON");
    p = fresh(kyubi, 49, ex); win(p);
    ck(p->digiTarget() == tao, "a well kept KYUBIMON with its wins becomes TAOMON");
    p = fresh(tao, 61, ex); win(p);
    ck(p->digiTarget() == sakuya, "TAOMON becomes SAKUYAMON");
    p->trAtk = 30; p->trDef = 15;
    ck(p->digiTarget() == sakuyax, "and a trained, well kept one SAKUYAMON X");
  }

  // the Jogress Mega has a route of its own: nothing is stranded
  {
    bool reach = false;
    for (int i = 0; i < EVO_COUNT; i++) if (EVO_TBL[i].to == susanoo) reach = true;
    ck(reach && DEX_TBL[susanoo].stage == 5, "SUSANOOMON can be reached by digivolving");
  }

  // a version-only branch always starts from a Digimon another version owns
  {
    bool ok = true;
    for (int i = 0; i < EVO_COUNT; i++) {
      if (EVO_TBL[i].region == EVO_ANY_REGION) continue;
      if (EVO_TBL[i].region != ex) ok = false;
      if (EVO_TBL[i].from >= rg.lo && EVO_TBL[i].from <= rg.hi) ok = false;
    }
    ck(ok, "version-only branches are VITAL EX's, out of other versions' Digimon");
  }

  printf("%s\n", bad ? "FAILURES" : "VITAL EX grows up its way without touching the other versions");
  return bad ? 1 : 0;
}
