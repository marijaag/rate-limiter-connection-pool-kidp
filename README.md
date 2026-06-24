# Connection Pool i Rate Limiter

Projektni rad iz predmeta **Konkurentno i distribuirano programiranje**.

Simulacija sistema u kome više klijenata istovremeno pokušava da pristupi ograničenom broju konekcija ka bazi podataka ili eksternom servisu, uz kontrolu brzine pristupa.

---

## Opis problema

Kada više niti (klijenata) istovremeno traži pristup ograničenom resursu, bez koordinacije dolazi do pojave zvane **race condition**, odnosno više niti misli da ima pravo na isti resurs u istom trenutku. Ovaj projekat demonstrira dva standardna mehanizma za rešavanje tog problema:

- **Rate limiter** — kontroliše *koliko brzo* novi zahtevi ulaze u sistem (N zahteva po sekundi)
- **Connection pool** — kontroliše *koliko zahteva istovremeno* koristi resurs (N aktivnih konekcija)

Stavljeno je da rate limiter stoji **pre** connection pool-a, jer je provera tokena jeftina operacija i klijenti koji čekaju na token ne bi trebalo da zauzimaju konekciju (skup resurs) dok ne dobiju dozvolu za prolaz.

---

## Implementacija

### Rate Limiter — Token Bucket algoritam

Koristi **token bucket** algoritam: kofa se puni do maksimalnog broja tokena (`max_tokens`), svaki zahtev troši jedan token, a pozadinska nit (`refill_worker`) periodično dopunjuje kofu.

Promenljive koje služe za sinhronizaciju:
- `sem_t sem_tokens` — semafor koji blokira klijenta dok nema dostupnih tokena
- `pthread_mutex_t mutex` — štiti `current_tokens` brojač od pojave race condition-a
- `pthread_t refill_thread` — pozadinska nit koja dopunjuje tokene

Ponašanje: **čekajuće** — klijent čeka dok se token ne dopuni, zahtev se ne odbacuje.

### Connection Pool

Drži fiksni niz ID-jeva konekcija organizovan kao **stek** (`connections[]`). Klijent uzima konekciju sa vrha (`--available_connections_count`), a vraća je na vrh (`available_connections_count++`).

Promenljive koje služe za sinhronizaciju:
- `sem_t sem_available` — blokira klijenta dok nema slobodnih konekcija (counting semafor inicijalizovan na `POOL_SIZE`)
- `pthread_mutex_t mutex` — štiti pristup nizu konekcija

### Konkurentnost

Svaki klijent se pokreće kao posebna nit (`pthread_create`). Niti dele iste instance `RateLimiter` i `ConnectionPool` struktura. Bez mutexa i semafora, istovremeni pristup ovim strukturama bi doveo do nedefinisanog ponašanja.

---

## Struktura fajlova

- `main.c` — Pokreće sistem: inicijalizuje rate limiter i connection pool, kreira jednu nit po klijentu (`pthread_create`), čeka da sve niti završe (`pthread_join`) i oslobađa resurse. Svaka klijentska nit prolazi kroz rate limiter, uzima konekciju iz pool-a, simulira upit i vraća konekciju.
- `rate_limiter.h` — Definicija `RateLimiter` strukture i deklaracije funkcija `rate_limiter_init`, `rate_limiter_wait`, `rate_limiter_destroy`.
- `rate_limiter.c` — Implementacija token bucket algoritma. `refill_worker` nit periodično dopunjuje kofu tokenima do maksimuma (`sem_post`). `rate_limiter_wait` blokira klijenta na semaforu dok token nije dostupan (`sem_wait`), bez odbacivanja zahteva.
- `connection_pool.h` — Definicija `ConnectionPool` strukture i deklaracije funkcija `pool_init`, `pool_acquire`, `pool_release`, `pool_destroy`.
- `connection_pool.c` — Implementacija pool-a. `pool_acquire` blokira klijenta ako su sve konekcije zauzete (`sem_wait`), pa uzima ID sa vrha steka pod mutexom. `pool_release` vraća ID na stek i signalizira čekajuću nit (`sem_post`).

---

## Parametri

| Parametar | Vrednost | Opis |
|-----------|---------|------|
| `NUM_CLIENTS` | 12 | Broj konkurentnih klijenata |
| `RATE_LIMIT_MAX_TOKENS` | 5 | Maksimalan broj zahteva po periodu |
| `POOL_SIZE` | 3 | Broj dostupnih konekcija |
| Trajanje upita | 800ms | Simulirano vreme izvršavanja upita |

Parametri su odabrani tako da su **oba mehanizma vidljivo aktivna**: pri stopi od 5 zahteva/sek i trajanju od 800ms, u normalnim uslovima su potrebne 4 istovremene konekcije (5 × 0.8 = 4), dok pool ima samo 3 — što znači da i rate limiter i pool dolaze do izražaja.

---

## Kompajliranje i pokretanje

Projekat je namenjen za Linux/UNIX sisteme. Za prevođenje se koristi `gcc` kompajler uz obavezno linkovanje `pthread` biblioteke.

```bash
# Build
make

# Pokretanje
./simulacija

# Brisanje build artefakata
make clean
```

---

## Ključni koncepti

**Mutex (`pthread_mutex_t`)** — obezbeđuje da samo jedna nit u datom trenutku može da čita ili menja deljenu promenljivu.

**Semafor (`sem_t`)** — generalizacija mutexa koja dozvoljava do N niti istovremeno. `sem_wait` uzima jedan "slot", `sem_post` ga vraća. Ako nema slobodnih slotova, nit čeka.

**Counting semafor** — semafor inicijalizovan na vrednost veću od 1. Oba semafora u ovom projektu su counting: `sem_tokens` (inicijalizovan na `max_tokens`) i `sem_available` (inicijalizovan na `POOL_SIZE`).

**Kondiciono čekanje** — nit koja čeka na semafor ne troši CPU u petlji (busy-wait), nego je operativni sistem stavlja u stanje mirovanja i budi je čim se resurs oslobodi.

---

## Tehnologije

- **Jezik:** C (C11 standard)
- **Niti:** POSIX Threads (`pthread.h`)
- **Sinhronizacija:** `pthread_mutex_t`, `sem_t` (`semaphore.h`)
