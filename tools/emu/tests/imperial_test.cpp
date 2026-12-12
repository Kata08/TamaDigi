// The IMPERIAL version: the Imperialdramon line from Digimon Adventure 02,
// with Vital Bracelet BE sprites. Two eggs, one destination, and care decides
// which of the three Imperialdramon modes it reaches. Found by NAME.
#include "Arduino.h"
#include "Preferences.h"
#include "pet.h"
#include "dex.h"
#include "noart.h"
#include <cstdio>
#include <cstring>
#ifndef TAMA_NATIVE_TEST
uint32_t g_seed = 104;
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

static Pet *fresh(int16_t dex, uint8_t lvl) {
  static Pet p;
  p.begin();
  p.dbgHatchAs(dex, false);
  p.ageMinutes = (uint32_t)(lvl - 1) * MINUTES_PER_LEVEL;
  p.fullness = p.joy = p.energy = p.hygiene = 100;
  p.careMistakes = 0; p.wins = 0;
  p.trAtk = p.trDef = p.trSpe = 0;
  return &p;
}

int main(){
  gRegionArt = 0xFFFF;

  int imp = -1;
  for (int r = 0; r < REGION_COUNT; r++) if (!strcmp(REGIONS[r].name, "IMPERIAL")) imp = r;
  ck(imp >= 0 && imp != REGION_ALL, "there is an IMPERIAL version");
  if (imp < 0) { printf("FAILURES\n"); return 1; }
  const RegionInfo &rg = REGIONS[imp];

  const int16_t chico = dexOf("CHICOMON"), leaf = dexOf("LEAFMON"), chibi = dexOf("CHIBIMON"),
    mino = dexOf("MINOMON"), vee = dexOf("VEEMON"), worm = dexOf("WORMMON"),
    exvee = dexOf("EXVEEMON"), sting = dexOf("STINGMON"), pail = dexOf("PAILDRAMON"),
    dino = dexOf("DINOBEEMON"), dm = dexOf("IMPERIAL DM"), fm = dexOf("IMPERIAL FM"),
    pm = dexOf("IMPERIAL PM");

  ck(rg.starterCount == 2 && rg.starters[0] == chico && rg.starters[1] == leaf && regionHatchable(imp),
     "its two Digi-Eggs hatch CHICOMON and LEAFMON");
  bool inside = true;
  for (int16_t d : {chico, leaf, chibi, mino, vee, worm, exvee, sting, pail, dino, dm, fm, pm})
    if (d < rg.lo || d > rg.hi) inside = false;
  ck(inside, "and every one of its Digimon is in its own dex block");
  bool drawable = true;
  for (int16_t d = rg.lo; d <= rg.hi; d++) if (!speciesHasArt(d)) drawable = false;
  ck(drawable, "every one has a sprite, so none is barred from hatching or the wild");

  {
    Pet *p = fresh(chico, 2);
    ck(p->canEvolveNow() && p->digiTarget() == chibi, "CHICOMON grows into CHIBIMON");
    p = fresh(leaf, 2);
    ck(p->digiTarget() == mino, "LEAFMON grows into MINOMON");
    p = fresh(chibi, 7); p->careMistakes = 9;
    ck(p->digiTarget() == vee, "CHIBIMON always becomes VEEMON");
    p = fresh(mino, 7);
    ck(p->digiTarget() == worm, "MINOMON always becomes WORMMON");
    p = fresh(vee, 25);
    ck(p->digiTarget() == exvee, "VEEMON becomes EXVEEMON");
    p = fresh(worm, 25);
    ck(p->digiTarget() == sting, "WORMMON becomes STINGMON");
  }

  // the Ultimate: care decides, behind the usual wins
  {
    Pet *p = fresh(exvee, 49);
    ck(p->digiTarget() == 0, "an EXVEEMON with no wins stays an EXVEEMON");
    for (int i = 0; i < p->winsNeeded(); i++) p->addWin();
    ck(p->digiTarget() == pail, "a well kept one with its wins becomes PAILDRAMON");
    p->careMistakes = 4;
    ck(p->digiTarget() == dino, "a neglected one DINOBEEMON");
    p = fresh(sting, 49);
    for (int i = 0; i < p->winsNeeded(); i++) p->addWin();
    ck(p->digiTarget() == pail, "a well kept STINGMON becomes PAILDRAMON too");
  }

  // the Mega: three Imperialdramon, by how well it was raised
  {
    Pet *p = fresh(pail, 61);
    ck(p->digiTarget() == 0, "a PAILDRAMON with no wins stays a PAILDRAMON");
    for (int i = 0; i < p->winsNeeded(); i++) p->addWin();
    ck(p->digiTarget() == dm, "an untrained one becomes DRAGON MODE");
    p->trAtk = 30; p->trDef = 15;
    ck(p->digiTarget() == fm, "a trained one with few mistakes FIGHTER MODE");
    p->trAtk = 50; p->trDef = 40;
    ck(p->digiTarget() == pm, "a perfect, well trained one PALADIN MODE");
    p->careMistakes = 1;
    ck(p->digiTarget() == fm, "and one mistake is enough to miss Paladin");
    p = fresh(dino, 61);
    for (int i = 0; i < p->winsNeeded(); i++) p->addWin();
    p->trAtk = 90; p->trDef = 90;
    ck(p->digiTarget() == dm, "every DINOBEEMON becomes DRAGON MODE");
    ck(DEX_TBL[dm].stage == 5 && DEX_TBL[fm].stage == 5 && DEX_TBL[pm].stage == 5,
       "all three modes are Megas");
  }

  {
    bool contained = true;
    for (int i = 0; i < EVO_COUNT; i++) {
      bool from = EVO_TBL[i].from >= rg.lo && EVO_TBL[i].from <= rg.hi;
      bool to = EVO_TBL[i].to >= rg.lo && EVO_TBL[i].to <= rg.hi;
      if (from != to) contained = false;
    }
    ck(contained, "no branch crosses between IMPERIAL and another version");
  }

  printf("%s\n", bad ? "FAILURES" : "the Imperialdramon line grows up the way it should");
  return bad ? 1 : 0;
}
