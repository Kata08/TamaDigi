// The RENAMON version: the Renamon EX tree of the Vital Bracelet Digital
// Monster, 17 Digimon. Pins the main line (Kyubimon, Taomon, Sakuyamon), the
// care branches, the fail form and the four Megas. Found by NAME.
#include "Arduino.h"
#include "Preferences.h"
#include "pet.h"
#include "dex.h"
#include "noart.h"
#include <cstdio>
#include <cstring>
#ifndef TAMA_NATIVE_TEST
uint32_t g_seed = 117;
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

  int ver = -1;
  for (int r = 0; r < REGION_COUNT; r++) if (!strcmp(REGIONS[r].name, "RENAMON")) ver = r;
  ck(ver >= 0 && ver != REGION_ALL, "there is a RENAMON version");
  if (ver < 0) { printf("FAILURES\n"); return 1; }
  const RegionInfo &rg = REGIONS[ver];

  const int16_t rele = dexOf("RELEMON"), poko = dexOf("POKOMON"), rena = dexOf("RENAMON"),
    kyubi = dexOf("KYUBIMON"), youko = dexOf("YOUKOMON"), icedevi = dexOf("ICEDEVIMON"),
    lynx = dexOf("LYNXMON"), kumbhira = dexOf("KUMBHIRAMON"), vikarala = dexOf("VIKARALAMON"),
    tao = dexOf("TAOMON"), dou = dexOf("DOUMON"), catura = dexOf("CATURAMON"),
    indara = dexOf("INDARAMON"), sakuya = dexOf("SAKUYAMON"), kuzuha = dexOf("KUZUHAMON MM"),
    parasi = dexOf("PARASIMON"), sakuyax = dexOf("SAKUYAMON X");

  ck(rg.starterCount == 1 && rg.starters[0] == rele && regionHatchable(ver), "its Digi-Egg hatches RELEMON");
  bool inside = true;
  for (int16_t d : {rele, poko, rena, kyubi, youko, icedevi, lynx, kumbhira, vikarala, tao, dou,
                    catura, indara, sakuya, kuzuha, parasi, sakuyax})
    if (d < rg.lo || d > rg.hi) inside = false;
  ck(inside && rg.hi - rg.lo + 1 == 17, "all 17 of the Renamon EX tree are in its own dex block");
  bool drawable = true;
  for (int16_t d = rg.lo; d <= rg.hi; d++) if (!speciesHasArt(d)) drawable = false;
  ck(drawable, "every one has a sprite, so none is barred from hatching or the wild");

  // the line that was asked for: Renamon -> Kyubimon -> Taomon -> Sakuyamon
  {
    Pet *p = fresh(rele, 2);
    ck(p->digiTarget() == poko, "RELEMON grows into POKOMON");
    p = fresh(poko, 7);
    ck(p->digiTarget() == rena, "POKOMON grows into RENAMON");
    p = fresh(rena, 25); p->trAtk = 30; p->trDef = 15;
    ck(p->digiTarget() == kyubi, "a well raised, trained RENAMON becomes KYUBIMON");
    p->careMistakes = 4;
    ck(p->digiTarget() == youko, "with a few mistakes, YOUKOMON");
    p->trAtk = p->trDef = 0;
    ck(p->digiTarget() == icedevi, "with a few mistakes and no training, ICEDEVIMON");
    p->careMistakes = 9;
    ck(p->digiTarget() == lynx, "and a neglected one LYNXMON, the fail form");

    p = fresh(kyubi, 49);
    ck(p->digiTarget() == 0, "a KYUBIMON with no wins stays a KYUBIMON");
    for (int i = 0; i < p->winsNeeded(); i++) p->addWin();
    ck(p->digiTarget() == tao, "a well kept KYUBIMON with its wins becomes TAOMON");
    p->careMistakes = 4;
    ck(p->digiTarget() == kumbhira, "with some mistakes KUMBHIRAMON");
    p->careMistakes = 9;
    ck(p->digiTarget() == catura, "and a neglected one CATURAMON");

    p = fresh(youko, 49);
    for (int i = 0; i < p->winsNeeded(); i++) p->addWin();
    ck(p->digiTarget() == dou, "a well kept YOUKOMON becomes DOUMON");
    p->careMistakes = 4;
    ck(p->digiTarget() == vikarala, "with some mistakes VIKARALAMON");
    p->careMistakes = 9;
    ck(p->digiTarget() == indara, "and a neglected one INDARAMON");

    p = fresh(tao, 61);
    ck(p->digiTarget() == 0, "a TAOMON with no wins stays a TAOMON");
    for (int i = 0; i < p->winsNeeded(); i++) p->addWin();
    ck(p->digiTarget() == sakuya, "with its wins TAOMON becomes SAKUYAMON");
    p->trAtk = 50; p->trDef = 40;
    ck(p->digiTarget() == sakuyax, "a perfect, well trained one SAKUYAMON X");
    p->careMistakes = 1;
    ck(p->digiTarget() == sakuya, "and one mistake is enough to miss it");

    p = fresh(dou, 61);
    for (int i = 0; i < p->winsNeeded(); i++) p->addWin();
    ck(p->digiTarget() == kuzuha, "an untrained DOUMON becomes KUZUHAMON MM");
    p->trAtk = 30; p->trDef = 15;
    ck(p->digiTarget() == sakuya, "a trained, well kept one SAKUYAMON");
    p = fresh(catura, 61);
    for (int i = 0; i < p->winsNeeded(); i++) p->addWin();
    ck(p->digiTarget() == parasi, "CATURAMON becomes PARASIMON");
    p = fresh(indara, 61);
    for (int i = 0; i < p->winsNeeded(); i++) p->addWin();
    ck(p->digiTarget() == kuzuha, "a well kept INDARAMON becomes KUZUHAMON MM");
    p->careMistakes = 4;
    ck(p->digiTarget() == parasi, "a neglected one PARASIMON");
    bool megas = true;
    for (int16_t d : {sakuya, kuzuha, parasi, sakuyax}) if (DEX_TBL[d].stage != 5) megas = false;
    ck(megas, "all four end forms are Megas");
  }

  {
    bool contained = true;
    for (int i = 0; i < EVO_COUNT; i++) {
      bool from = EVO_TBL[i].from >= rg.lo && EVO_TBL[i].from <= rg.hi;
      bool to = EVO_TBL[i].to >= rg.lo && EVO_TBL[i].to <= rg.hi;
      if (from != to) contained = false;
    }
    ck(contained, "no branch crosses between RENAMON and another version");
  }

  printf("%s\n", bad ? "FAILURES" : "Renamon grows up the way the Vital Bracelet tree says");
  return bad ? 1 : 0;
}
