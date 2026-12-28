#ifndef MODUL2_PRIORITAS_H
#define MODUL2_PRIORITAS_H

#include "modul4_database.h"
#include <string>
#include <vector>

// ===================== MODUL 2: PRIORITAS & PROGRES =====================
int hitungSisaHari(std::string deadlineStr);
double hitungSisaJamTugas(Tugas t);
std::string getStatusTugas(Tugas t);
double hitungSkorPrioritas(Tugas t);
void urutkanTugasVec(std::vector<Tugas>& data);
std::vector<Tugas> ambilTugasUserAktif();
int cariIndeksById(int id);
void tampilBannerPengingat();
void tampilTabelTugas();
void aksiUpdateProgres();

#endif // MODUL2_PRIORITAS_H
