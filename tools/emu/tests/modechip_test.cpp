// MODE CHIP and DIGI-EGG: the two bag items found after wild wins. A mode chip
// turns a Mega into its next mode (Imperialdramon Dragon -> Fighter ->
// Paladin) without resetting it; a Digi-Egg hatches a spare Baby I of the
// version being played into the party, leaving the pet alone.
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

#include "items.h"
#include "inventory.h"
#include "party.h"

static Pet *fresh(int16_t dex, uint8_t lvl, uint8_t region) {
  static Pet p;
  p.begin();
  p.region = region;
  p.dbgHatchAs(dex, false);
  p.ageMinutes = (uint32_t)(lvl - 1) * MINUTES_PER_LEVEL;
  p.careMistakes = 0; p.wins = 0;
  return &p;
}

int main(){
  gRegionArt = 0xFFFF;
  const int16_t dm = dexOf("IMPERIAL DM"), fm = dexOf("IMPERIAL FM"), pm = dexOf("IMPERIAL PM"),
    pail = dexOf("PAILDRAMON");
  int imp = -1, v1 = -1;
  for (int r = 0; r < REGION_COUNT; r++) {
    if (!strcmp(REGIONS[r].name, "IMPERIAL")) imp = r;
    if (!strcmp(REGIONS[r].name, "VER.1")) v1 = r;
  }

  // --- the items themselves ---------------------------------------------
  ck(IT_DIGIEGG > IT_SPDCHIP && IT_MODECHIP > IT_DIGIEGG && ITEM_COUNT == IT_MODECHIP + 1,
     "the two new items were APPENDED, so no stored item key moved");
  ck(!strcmp(itemEntry(IT_DIGIEGG).name, "DIGI-EGG") && !strcmp(itemEntry(IT_MODECHIP).name, "MODE CHIP"),
     "they are the DIGI-EGG and the MODE CHIP");
  ck(itemUsableInField(IT_DIGIEGG) && itemUsableInField(IT_MODECHIP), "both can be used from the bag");
  ck(!itemUsableInBattle(IT_DIGIEGG) && !itemUsableInBattle(IT_MODECHIP),
     "neither shows up in the battle bag");
  ck(itemUsableInBattle(IT_SCANCHIP) && itemUsableInBattle(IT_SMRECOVERY) &&
     itemUsableInBattle(IT_ALLCURE) && !itemUsableInBattle(IT_ATKCHIP),
     "the battle bag still holds exactly what it did");
  {
    Inventory inv; inv.clear();
    bool sawEgg = false, sawChip = false;
    uint32_t total = inv.weightTotal();
    for (uint32_t roll = 0; roll < total; roll++) {
      ItemKey k = inv.weightedDrop(roll);
      if (k == IT_DIGIEGG) sawEgg = true;
      if (k == IT_MODECHIP) sawChip = true;
    }
    ck(total > 0 && sawEgg && sawChip, "a wild win really can drop either one");
  }

  // --- mode changes ----------------------------------------------------
  {
    Pet *p = fresh(dm, 70, imp);
    ck(p->modeTarget() == fm, "DRAGON MODE's next mode is FIGHTER MODE");
    p->trAtk = 40; p->careMistakes = 3;
    uint8_t lv = p->level(), tr = p->trAtk, cm = p->careMistakes;
    ck(p->modeChange() && p->speciesId == fm, "a MODE CHIP turns it into FIGHTER MODE");
    ck(p->level() == lv && p->trAtk == tr && p->careMistakes == cm,
       "keeping its level, training and care: a mode change is not a new stage");
    ck(p->isRegistered(fm), "and FIGHTER MODE is registered as raised");
    ck(p->modeTarget() == pm && p->modeChange() && p->speciesId == pm,
       "a second chip turns FIGHTER MODE into PALADIN MODE");
    ck(p->modeTarget() == 0 && !p->modeChange() && p->speciesId == pm,
       "PALADIN MODE has no next mode, so a chip does nothing");
    p = fresh(pail, 55, imp);
    ck(p->modeTarget() == 0 && !p->modeChange() && p->speciesId == pail,
       "a Digimon without modes is untouched");
  }

  // --- the Digi-Egg ----------------------------------------------------
  {
    Pet *p = fresh(dm, 70, imp);
    const int16_t before = p->speciesId;
    const uint32_t age = p->ageMinutes;
    bool inVersion = true, baby = true, level1 = true;
    const RegionInfo &rg = REGIONS[imp];
    for (int i = 0; i < 40; i++) {
      PartyMon m;
      if (!p->hatchSpareEgg(m)) { inVersion = false; break; }
      bool listed = false;
      for (uint8_t k = 0; k < rg.starterCount; k++) if (rg.starters[k] == m.dex) listed = true;
      if (!((m.dex >= rg.lo && m.dex <= rg.hi) || listed)) inVersion = false;
      if (DEX_TBL[m.dex].stage != 0) baby = false;
      if (m.level != 1 || m.stateVersion != 1) level1 = false;
    }
    ck(inVersion, "a Digi-Egg hatches a Digimon of the version being played");
    ck(baby && level1, "and it is a fresh level 1 Baby I");
    ck(p->speciesId == before && p->ageMinutes == age, "your own Digimon is left exactly as it was");
    p = fresh(dexOf("AGUMON"), 20, v1);
    PartyMon m;
    ck(p->hatchSpareEgg(m) && m.dex >= REGIONS[v1].lo && m.dex <= REGIONS[v1].hi,
       "in VER.1 it hatches a VER.1 Digimon");
  }

  printf("%s\n", bad ? "FAILURES" : "mode chips and Digi-Eggs work");
  return bad ? 1 : 0;
}
