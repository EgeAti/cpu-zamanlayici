#include <stdio.h>

#define MAX_SUREC 20
#define MAX_BLOK 200
#define SATIR_BLOK_LIMIT 6

/*
 * Yazan: Kerem
 * Gorev: Sabit boyutlu paralel dizileri ve sayaclari her algoritma oncesi sifirlar.
 */
void sistemi_sifirla(int n, const int gelis[], const int cpu_suresi[],
                     int kalan_sure[], int tamamlandi[], int bitis[],
                     int donus[], int bekleme[], int *gant_adet,
                     int *baglam_degisimi) {
    int i;
    for (i = 0; i < n; i++) {
        kalan_sure[i] = cpu_suresi[i];
        tamamlandi[i] = 0;
        bitis[i] = 0;
        donus[i] = 0;
        bekleme[i] = 0;
    }
    (void)gelis;
    *gant_adet = 0;
    *baglam_degisimi = 0;
}

/*
 * Yazan: Kerem
 * Gorev: Gant semasina yeni bir blok ekler ve onceki surec bloguna gore
 *        baglam degisimi (context switch) sayisini gunceller.
 *        (static degisken son calisan surec numarasini algoritmalar arasi hatirlar.)
 */
void gant_blok_ekle(int blok_tipi, int surec_no, int baslangic, int bitis_zamani,
                    int gant_tip[], int gant_no[], int gant_bas[],
                    int gant_bit[], int *gant_adet, int *baglam_degisimi,
                    int sifirla_onceki) {
    static int son_calisan_surec = -1;

    if (sifirla_onceki) {
        son_calisan_surec = -1;
    }

    if (*gant_adet >= MAX_BLOK) {
        return;
    }

    /* blok_tipi: 1 -> Surec blogu [Pn bas-bit], 0 -> Bos blok [BOS bas-bit] */
    if (blok_tipi == 1) {
        if (son_calisan_surec != -1 && son_calisan_surec != surec_no) {
            (*baglam_degisimi)++;
        }
        son_calisan_surec = surec_no;
    }

    gant_tip[*gant_adet] = blok_tipi;
    gant_no[*gant_adet] = surec_no;
    gant_bas[*gant_adet] = baslangic;
    gant_bit[*gant_adet] = bitis_zamani;
    (*gant_adet)++;
}

/*
 * Yazan: Ege
 * Gorev: Bitmemis surecler arasinda en erken gelis zamanini bulur.
 */
int en_erken_gelis_zamani(int n, const int gelis[], const int tamamlandi[]) {
    int i;
    int min_gelis = -1;
    for (i = 0; i < n; i++) {
        if (!tamamlandi[i]) {
            if (min_gelis == -1 || gelis[i] < min_gelis) {
                min_gelis = gelis[i];
            }
        }
    }
    return min_gelis;
}

/*
 * Yazan: Ege
 * Gorev: Tum sureclerin tamamlanip tamamlanmadigini kontrol eder (1: bitti, 0: var).
 */
int tum_surecler_bitti_mi(int n, const int tamamlandi[]) {
    int i;
    for (i = 0; i < n; i++) {
        if (!tamamlandi[i]) {
            return 0;
        }
    }
    return 1;
}

/*
 * Yazan: Ege
 * Gorev: FCFS (First Come First Served) algoritmasini calistirir.
 *        Esitlikte gelis erken olan, o da esitse surec numarasi kucuk olan secilir.
 */
void fcfs_calistir(int n, const int id[], const int gelis[],
                   const int cpu_suresi[], int kalan_sure[], int tamamlandi[],
                   int bitis[], int donus[], int bekleme[],
                   int gant_tip[], int gant_no[], int gant_bas[],
                   int gant_bit[], int *gant_adet, int *baglam_degisimi) {
    int saat = 0;
    gant_blok_ekle(0, 0, 0, 0, gant_tip, gant_no, gant_bas, gant_bit,
                   gant_adet, baglam_degisimi, 1);

    while (!tum_surecler_bitti_mi(n, tamamlandi)) {
        int secili = -1;
        int i;

        for (i = 0; i < n; i++) {
            if (!tamamlandi[i] && gelis[i] <= saat) {
                if (secili == -1 ||
                    gelis[i] < gelis[secili] ||
                    (gelis[i] == gelis[secili] && id[i] < id[secili])) {
                    secili = i;
                }
            }
        }

        if (secili == -1) {
            int sonraki_gelis = en_erken_gelis_zamani(n, gelis, tamamlandi);
            if (sonraki_gelis > saat) {
                gant_blok_ekle(0, 0, saat, sonraki_gelis, gant_tip, gant_no,
                               gant_bas, gant_bit, gant_adet, baglam_degisimi, 0);
                saat = sonraki_gelis;
            }
        } else {
            int bas = saat;
            saat += kalan_sure[secili];
            kalan_sure[secili] = 0;
            tamamlandi[secili] = 1;
            bitis[secili] = saat;
            donus[secili] = bitis[secili] - gelis[secili];
            bekleme[secili] = donus[secili] - cpu_suresi[secili];

            gant_blok_ekle(1, id[secili], bas, saat, gant_tip, gant_no,
                           gant_bas, gant_bit, gant_adet, baglam_degisimi, 0);
        }
    }
}

/*
 * Yazan: Ahmet
 * Gorev: Kesintisiz SJF (Shortest Job First) algoritmasini calistirir.
 *        Esitlikte CPU suresi kisa, o da esitse gelis erken, yine esitse ID kucuk secilir.
 */
void sjf_calistir(int n, const int id[], const int gelis[],
                  const int cpu_suresi[], int kalan_sure[], int tamamlandi[],
                  int bitis[], int donus[], int bekleme[],
                  int gant_tip[], int gant_no[], int gant_bas[],
                  int gant_bit[], int *gant_adet, int *baglam_degisimi) {
    int saat = 0;
    gant_blok_ekle(0, 0, 0, 0, gant_tip, gant_no, gant_bas, gant_bit,
                   gant_adet, baglam_degisimi, 1);

    while (!tum_surecler_bitti_mi(n, tamamlandi)) {
        int secili = -1;
        int i;

        for (i = 0; i < n; i++) {
            if (!tamamlandi[i] && gelis[i] <= saat) {
                if (secili == -1 ||
                    cpu_suresi[i] < cpu_suresi[secili] ||
                    (cpu_suresi[i] == cpu_suresi[secili] && gelis[i] < gelis[secili]) ||
                    (cpu_suresi[i] == cpu_suresi[secili] && gelis[i] == gelis[secili] && id[i] < id[secili])) {
                    secili = i;
                }
            }
        }

        if (secili == -1) {
            int sonraki_gelis = en_erken_gelis_zamani(n, gelis, tamamlandi);
            if (sonraki_gelis > saat) {
                gant_blok_ekle(0, 0, saat, sonraki_gelis, gant_tip, gant_no,
                               gant_bas, gant_bit, gant_adet, baglam_degisimi, 0);
                saat = sonraki_gelis;
            }
        } else {
            int bas = saat;
            saat += kalan_sure[secili];
            kalan_sure[secili] = 0;
            tamamlandi[secili] = 1;
            bitis[secili] = saat;
            donus[secili] = bitis[secili] - gelis[secili];
            bekleme[secili] = donus[secili] - cpu_suresi[secili];

            gant_blok_ekle(1, id[secili], bas, saat, gant_tip, gant_no,
                           gant_bas, gant_bit, gant_adet, baglam_degisimi, 0);
        }
    }
}

/*
 * Yazan: Ahmet
 * Gorev: Round Robin (dairesel tur tabanli) zamanlama algoritmasini calistirir.
 */
void round_robin_calistir(int n, const int id[], const int gelis[],
                          const int cpu_suresi[], int quantum, int kalan_sure[],
                          int tamamlandi[], int bitis[], int donus[],
                          int bekleme[], int gant_tip[], int gant_no[],
                          int gant_bas[], int gant_bit[], int *gant_adet,
                          int *baglam_degisimi) {
    int saat = 0;
    gant_blok_ekle(0, 0, 0, 0, gant_tip, gant_no, gant_bas, gant_bit,
                   gant_adet, baglam_degisimi, 1);

    while (!tum_surecler_bitti_mi(n, tamamlandi)) {
        int turda_calisan_var = 0;
        int i;

        for (i = 0; i < n; i++) {
            if (!tamamlandi[i] && gelis[i] <= saat) {
                int calisma = (kalan_sure[i] < quantum) ? kalan_sure[i] : quantum;
                int bas = saat;
                saat += calisma;
                kalan_sure[i] -= calisma;
                turda_calisan_var = 1;

                gant_blok_ekle(1, id[i], bas, saat, gant_tip, gant_no,
                               gant_bas, gant_bit, gant_adet, baglam_degisimi, 0);

                if (kalan_sure[i] == 0) {
                    tamamlandi[i] = 1;
                    bitis[i] = saat;
                    donus[i] = bitis[i] - gelis[i];
                    bekleme[i] = donus[i] - cpu_suresi[i];
                }
            }
        }

        if (!turda_calisan_var) {
            int sonraki_gelis = en_erken_gelis_zamani(n, gelis, tamamlandi);
            if (sonraki_gelis > saat) {
                gant_blok_ekle(0, 0, saat, sonraki_gelis, gant_tip, gant_no,
                               gant_bas, gant_bit, gant_adet, baglam_degisimi, 0);
                saat = sonraki_gelis;
            }
        }
    }
}

/*
 * Yazan: Kerem
 * Gorev: Ortalama bekleme ve ortalama donus surelerini pointer parametrelerle dondurur.
 */
void ortalamalar(int n, const int bekleme[], const int donus[],
                 double *ort_bekleme, double *ort_donus) {
    int i;
    int toplam_bekleme = 0;
    int toplam_donus = 0;

    for (i = 0; i < n; i++) {
        toplam_bekleme += bekleme[i];
        toplam_donus += donus[i];
    }

    if (n > 0) {
        *ort_bekleme = (double)toplam_bekleme / n;
        *ort_donus = (double)toplam_donus / n;
    } else {
        *ort_bekleme = 0.0;
        *ort_donus = 0.0;
    }
}

/*
 * Yazan: Ege
 * Gorev: Gant semasini her satirda en fazla 6 blok olacak sekilde ekrana yazar.
 */
void gant_yazdir(int gant_adet, const int gant_tip[], const int gant_no[],
                 const int gant_bas[], const int gant_bit[]) {
    int i;
    printf("Gantt Semasi:\n");
    for (i = 0; i < gant_adet; i++) {
        if (gant_tip[i] == 1) {
            printf("[P%d %d-%d] ", gant_no[i], gant_bas[i], gant_bit[i]);
        } else {
            printf("[BOS %d-%d] ", gant_bas[i], gant_bit[i]);
        }
        if ((i + 1) % SATIR_BLOK_LIMIT == 0) {
            printf("\n");
        }
    }
    if (gant_adet % SATIR_BLOK_LIMIT != 0) {
        printf("\n");
    }
}

/*
 * Yazan: Ahmet
 * Gorev: Surec bazli sonuc tablosunu, ozet degerleri ve baglam degisimini yazdirir.
 */
void rapor_yazdir(const char *algoritma_adi, int n, const int id[],
                  const int gelis[], const int cpu_suresi[], const int bitis[],
                  const int donus[], const int bekleme[], int gant_adet,
                  const int gant_tip[], const int gant_no[],
                  const int gant_bas[], const int gant_bit[],
                  int baglam_degisimi, double *out_ort_bekleme) {
    double ort_b = 0.0;
    double ort_d = 0.0;
    int i;

    printf("\n=== %s ===\n", algoritma_adi);
    gant_yazdir(gant_adet, gant_tip, gant_no, gant_bas, gant_bit);

    printf("\nSurec | Gelis | CPU | Bitis | Donus | Bekleme\n");
    for (i = 0; i < n; i++) {
        printf("P%-4d | %-5d | %-3d | %-5d | %-5d | %-7d\n",
               id[i], gelis[i], cpu_suresi[i], bitis[i], donus[i], bekleme[i]);
    }

    ortalamalar(n, bekleme, donus, &ort_b, &ort_d);
    printf("\nOrtalama Bekleme Suresi: %.2f\n", ort_b);
    printf("Ortalama Donus Suresi:   %.2f\n", ort_d);
    printf("Baglam Degisimi:         %d\n", baglam_degisimi);

    *out_ort_bekleme = ort_b;
}

/*
 * Yazan: Kerem, Ege ve Ahmet (Ortak)
 * Gorev: Girdileri okur, FCFS, SJF ve Round Robin algoritmalarini sirayla
 *        calistirir ve sonunda ortalama bekleme surelerini karsilastirir.
 */
int main(void) {
    int n, quantum;
    int id[MAX_SUREC];
    int gelis[MAX_SUREC];
    int cpu_suresi[MAX_SUREC];

    int kalan_sure[MAX_SUREC];
    int tamamlandi[MAX_SUREC];
    int bitis[MAX_SUREC];
    int donus[MAX_SUREC];
    int bekleme[MAX_SUREC];

    int gant_tip[MAX_BLOK];
    int gant_no[MAX_BLOK];
    int gant_bas[MAX_BLOK];
    int gant_bit[MAX_BLOK];
    int gant_adet = 0;
    int baglam_degisimi = 0;

    double ort_fcfs = 0.0, ort_sjf = 0.0, ort_rr = 0.0;
    int i;
    printf("Surec sayisini giriniz (1-%d): ", MAX_SUREC);
    if (scanf("%d", &n) != 1 || n <= 0 || n > MAX_SUREC) {
        return 1;
    }
    printf("Her surec icin gelis ve CPU suresini giriniz (Gelis CPU): (sayi, sayi)\n");
    for (i = 0; i < n; i++) {
        id[i] = i + 1;
        if (scanf("%d %d", &gelis[i], &cpu_suresi[i]) != 2) {
            return 1;
        }
    }

    printf("Quantum degerini giriniz: ");
    if (scanf("%d", &quantum) != 1 || quantum <= 0) {
        return 1;
    }

    /* 1. FCFS */
    sistemi_sifirla(n, gelis, cpu_suresi, kalan_sure, tamamlandi, bitis,
                    donus, bekleme, &gant_adet, &baglam_degisimi);
    fcfs_calistir(n, id, gelis, cpu_suresi, kalan_sure, tamamlandi, bitis,
                  donus, bekleme, gant_tip, gant_no, gant_bas, gant_bit,
                  &gant_adet, &baglam_degisimi);
    rapor_yazdir("FCFS", n, id, gelis, cpu_suresi, bitis, donus, bekleme,
                 gant_adet, gant_tip, gant_no, gant_bas, gant_bit,
                 baglam_degisimi, &ort_fcfs);

    /* 2. SJF */
    sistemi_sifirla(n, gelis, cpu_suresi, kalan_sure, tamamlandi, bitis,
                    donus, bekleme, &gant_adet, &baglam_degisimi);
    sjf_calistir(n, id, gelis, cpu_suresi, kalan_sure, tamamlandi, bitis,
                 donus, bekleme, gant_tip, gant_no, gant_bas, gant_bit,
                 &gant_adet, &baglam_degisimi);
    rapor_yazdir("SJF", n, id, gelis, cpu_suresi, bitis, donus, bekleme,
                 gant_adet, gant_tip, gant_no, gant_bas, gant_bit,
                 baglam_degisimi, &ort_sjf);

    /* 3. Round Robin */
    sistemi_sifirla(n, gelis, cpu_suresi, kalan_sure, tamamlandi, bitis,
                    donus, bekleme, &gant_adet, &baglam_degisimi);
    round_robin_calistir(n, id, gelis, cpu_suresi, quantum, kalan_sure,
                         tamamlandi, bitis, donus, bekleme, gant_tip, gant_no,
                         gant_bas, gant_bit, &gant_adet, &baglam_degisimi);
    rapor_yazdir("Round Robin", n, id, gelis, cpu_suresi, bitis, donus, bekleme,
                 gant_adet, gant_tip, gant_no, gant_bas, gant_bit,
                 baglam_degisimi, &ort_rr);

    /* Karsilastirma (Esitlikte: FCFS -> SJF -> Round Robin) */
    printf("\n=== Karsilastirma (Ortalama Bekleme Suresi) ===\n");
    printf("FCFS: %.2f | SJF: %.2f | Round Robin: %.2f\n",
           ort_fcfs, ort_sjf, ort_rr);

    if (ort_fcfs <= ort_sjf && ort_fcfs <= ort_rr) {
        printf("En dusuk ortalama bekleme suresi: FCFS (%.2f)\n", ort_fcfs);
    } else if (ort_sjf <= ort_rr) {
        printf("En dusuk ortalama bekleme suresi: SJF (%.2f)\n", ort_sjf);
    } else {
        printf("En dusuk ortalama bekleme suresi: Round Robin (%.2f)\n", ort_rr);
    }

    return 0;
}