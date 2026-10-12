# ReMinix — план текущих работ (2026-10-07)

> Рабочий план на ближайшие шаги этапа модернизации: сверка плана
> `docs/modernization.md` с фактом, решения владельца 2026-10-07 и порядок работ
> до конца А1 и MSG. Отмечать выполненное прямо здесь (дата + коммит). Когда А1 и
> MSG закончены, план переносится в `modernization.md` и этот файл удаляется
> или заменяется следующим.

Порядок: восстановить сборочную среду вместе с формальным А5, сделать отложенные
исправления, затем А1 и MSG небольшими подшагами, каждый из которых заканчивается
собираемой и проходящей проверку системой. А2/А3, А4 и направление Б — после
окончания А1 и MSG.

## 1. Состояние на 2026-10-07

Рабочее дерево совпадает с `fc5cf831c`. Попытка сделать А1 и MSG за одну сессию
отменена владельцем (`git reset --hard`): в коде ничего из А1/MSG нет.

**Сделано.**
- Этап 0 (0.1–0.6) полностью: QEMU 11.1 и прогон `minix/tests`, тесты на хосте,
  аудит типов, `kyield`, импорт dtc/libfdt/DTS, libfdt в ядре earm.
- SMP на i386 — раньше, чем стоит в плане: спинлоки MCS, BSP = CPU 0, IPI,
  размещение служб по CPU через RS, `max_wait`, прерывания за драйвером,
  `no_apic=0` по умолчанию. Последний полный прогон — 103/103 на 8 CPU.
- Документы: схема типов памяти (`types-audit.md` §9а), раскладка сообщений
  64 байта (`messages.md` §14а), Pentium M как минимальный x86, однопроцессорная
  сборка i386 сохраняется (`fc5cf831c`).

**Не сделано.** А1, MSG, А2, А3, А6, А7, направление Б, В1–В4.
- А4 — частично: нет API данных «на CPU» (`cpuid` из адреса стека через `u32_t`),
  общих атомарных операций и барьеров, проверок спинлоков.
- А5 — по сути готов, формально нет: `SMP ?= no` в `build.mk`; после MCS и IPI не
  было полного прогона SMP-ядра на 1 CPU и однопроцессорного ядра.

**Открыто.** Остановка стенда при случайном стрессе (`testing.md` §5.9);
балансировщик пользовательских процессов в SCHED; B4 (x2APIC); вопросы ARM 1–3;
вопросы 4–5 `modernization.md` (объём SMP, live update VM).

**Расхождения плана с фактом.**
1. Схема `modernization.md` показывает А1 → … → А5, а SMP (4a частично, 4b) уже
   сделан раньше А1–А3.
2. `handoff.md` устарел: документы уже закоммичены; ссылается на удалённый
   `obj/msgscheme/layout.py`; подразумевает собранные деревья в `obj/`.
3. А1 одним шагом не выполняет правило «каждый шаг заканчивается работающей
   системой» — нужен разбор на подшаги (§5).

**Среда.** `obj/` очищен, остался только `obj/test-logs/`: деревьев `i386`,
`i386-smp`, `evbearm-el` и тулчейнов нет, первая сборка соберёт кросс-тулчейн
заново. Docker-образы `reminix-build` и `reminix-uboot-psci` на месте.

**Уроки отменённой попытки.**
- `messages.md` §13 ошибается: ветка `SCHEDCTL_FLAG_KERNEL` живая
  (`libsys/sched_start.c:72`, службы со `scheduler KERNEL`, например tty).
- `vir_addr_t` = `uintptr_t` на i386 — `unsigned int`, а `vir_bytes` был
  `unsigned long`: все `%lx` для бывших `vir_bytes` становятся ошибками
  `-Wformat` (ядро собирается с `-Werror`).
- `lapic_addr` хранит физический адрес до включения страничной адресации и
  виртуальный после.
- `do_memset()` всегда возвращает `OK`, даже если `vm_memset()` вернул
  `VMSUSPEND` (`arch/i386/memory.c:582`) — скрытая ошибка независимо от А1.
- Псевдогрант есть и в `SYS_UMAP`: номер гранта в поле адреса
  (`do_umap_remote.c:64`, at_wini с `VM_GRANT`).
- Объём А1+MSG разом: около 2070 строк `vir_bytes` в 332 файлах, около 280
  типов сообщений со всеми отправителями и получателями.

## 2. Решения владельца (2026-10-07)

| № | Вопрос | Решение |
|---|---|---|
| 1 | Разбиение А1/MSG на подшаги; сначала синонимы типов, потом переключение | принято |
| 2 | Проверка подшагов, где машинный код не меняется | только сравнение дизассемблера, без загрузки и прогонов |
| 3 | Когда делать А5 формально | сразу, первым шагом |
| 4 | №2 `TTY_FKEY_CONTROL` и №5 (протоколы на совпадении смещений) | в MSG |
| 5 | `AC_LOWER4G` (DMA-память ниже 4 ГБ) | отложить до А3 (зона `PMF_DMA` у buddy) |
| 6 | Когда начинать А2/А3 | после окончания А1 и MSG |
| 7 | Вопросы ARM 1–2 и начало направления Б | после окончания А1 и MSG |
| 8 | earm на каждом подшаге | только сборка, без `test-earm`/`run-earm` |

## 3. Правила проверки

| Вид подшага | Проверка |
|---|---|
| машинный код не меняется (синонимы, переименования, форматы) | сравнение дизассемблера ядра, серверов, драйверов и библиотек i386 (`SMP=yes` и `SMP=no`) с предыдущим коммитом (`docker/disasm.sh`); earm — сборка |
| содержательный | сборка i386 `SMP=yes` и `SMP=no`, сборка earm; полный `minix/tests`: однопроцессорное ядро на 1 CPU, SMP-ядро на 1 и 4 CPU; `host-test` |
| меняет раскладки (MSG) | как содержательный + `host-test HOST_TESTS=abi64` |

- Если дизассемблер разошёлся там, где не должен, — разобрать расхождение;
  подшаг переходит в «содержательные» только с объяснением причины.
- Каждый подшаг — отдельный коммит (по команде владельца); `master` после каждого
  собирается и загружается.

## 4. Порядок работ

1. **Среда и А5** (§4.1).
2. **Отложенные исправления** — каждое отдельным коммитом (§4.2).
3. **А1** — подшаги А1.0–А1.8 (§5).
4. **MSG** — MSG.0, затем группы протоколов (§6); начинается после А1.4 и идёт
   вперемежку с А1.5–А1.8.
5. **После А1 и MSG** — А2/А3, А4, направление Б (§7).

### 4.1 Среда и А5 — выполнено 2026-10-08, `2c879b721`

- [x] SMP по умолчанию в `docker/build.mk` — `SMP ?= yes` только для i386
      (`$(if $(filter i386,$(ARCH)),yes,no)`: на earm SMP нет, иначе `sdimage`
      собирался бы с `CONFIG_SMP` в `obj/evbearm-el-smp`), `SMP=no` остаётся;
      справка `#>`, примеры в `docker-build.md`, `testing.md` §1 (2026-10-08).
- [x] Сборки (2026-10-07, `restore-20261007-1116.summary`): `hdimage SMP=no`
      1133 с (с тулчейном), `hdimage SMP=yes` 1079 с, `sdimage BOARD=beaglebone`
      558 с, `host-test` PASS (16 программ, 6 известных TODO).
- [x] Полные прогоны (2026-10-07): однопроцессорное ядро 1 CPU, SMP-ядро на 1
      и 4 CPU — 103/103 PASS, `tests time` 1386,0 / 1413,4 / 1572,6 с
      (`testing.md` §2). Эталон HEAD и приёмка А5.
- [x] Эталонный `scan64.py` (2026-10-07) — `types-audit.md` §2.1, «Эталон перед
      А1»; `obj/abi64-scan/summary.txt`.
- [x] Эталонные дизассемблеры (2026-10-08) — `docker/disasm.sh snapshot
      fc5cf831c` → `obj/disasm/fc5cf831c/{i386,i386-smp}` (242 файла на
      вариант); сравнение — `docker/disasm.sh compare` (`docker-build.md` §4.1).
- [x] Документы: А5 отмечен в `modernization.md` (2026-10-08).

### 4.2 Отложенные исправления

Нумерация — `handoff.md`, «Отложенные исправления»; №9 и №10 новые.

**№1, 9, 3, 4, 8 (часть), 10, 7 (часть) — внесены 2026-10-08, проверены одним
пакетом** (решение владельца): сборки с нуля i386 обоих вариантов и earm,
`host-test` PASS, полные прогоны 103/103 — однопроцессорное ядро 1 CPU 1385,6 с,
SMP-ядро 1 CPU 1417,5 с, 4 CPU 1549,3 с (эталон 1386,0 / 1413,4 / 1572,6).
`disasm.sh compare --funcs` с эталоном `fc5cf831c`: код изменился только в
`do_vsafecopy`, `do_memset`, ptyfs (`make_name`, встроен в `ptyfs_getdents`/
`ptyfs_other`), `do_mount`, `pthread_mutex_trylock`; `mount_fs` — только
`__LINE__`; №7 и №8 машинный код не изменили; коммиты 2026-10-09: №1 `90fa8921c`, №9 `015f91abb`, №3 `36054437c`, №4 `882741e2f`, №8 `d0895d67c`, №10 `64262cc3a`, №7 `be5ce2e5f`.

| № | Что | Когда |
|---|---|---|
| 1 | `do_vsafecopy`: проверка `0 <= els <= SCPVEC_NR` — ошибка безопасности | первым |
| 9 | `do_memset()` теряет `VMSUSPEND` | до А1.2 (А1.2 переделывает `sys_memset`) |
| 3 | `ptyfs.c:59` — `sizeof(name)` вместо `size` | сейчас |
| 4 | `vfs/mount.c:113` — копируется `sizeof(mount_label)` вместо `label_len` | сейчас |
| 8 (часть) | `do_irqctl.c:166` — `1 << notify_id` | сейчас |
| 10 | `libmthread/pthread_compat.c`: `pthread_mutex_trylock` вызывает сам себя | сейчас |
| 7 (часть) | `u64.h` (`ex64lo` → `uint32_t`), `int`↔`ssize_t` в прототипах, `kinfo.vm_allocated_bytes` | сейчас |
| 7 (часть) | `libfsdriver/call.c:241`, `iovec_s_t`/`iovec_t` | в А1.4 (псевдогранты) |
| 8 (часть) | `SVMCTL_MRG_EP2/ADDR2`, обрезка в `sys_umap`/`sys_sprof` | в А1.3 |
| 8 (часть) | `req_lookup` `path_size`, `req_peek` ≥ 4 ГБ | в MSG (VFS↔ФС) |
| 2 | `TTY_FKEY_CONTROL` | в MSG (решение 4) |
| 5 | `BUSC_PCI_RESCAN`, `IOMMU_MAP`, `VM_RS_CTL_LEN`, `RS_UPDATE` | в MSG (решение 4) |
| 6 | обнуление сообщений | в MSG (правило 7 §14а) |

## 5. А1 по подшагам

Приём: новые типы §9а сначала вводятся **синонимами нынешних**, имена и форматы
меняются при неизменном машинном коде, определения переключаются в конце. Ошибки
`-Wformat` от `vir_addr_t` = `unsigned int` собираются в одном подшаге (А1.6), а
не во всех 332 файлах сразу.

| Подшаг | Содержание | Проверка |
|---|---|---|
| А1.0 | заголовок с типами §9а (`phys_addr_t`, `vir_addr_t`, `dma_addr_t`, `pfn_t`) как синонимами нынешних (`vir_addr_t` — прежний `unsigned long`); `PRIxPHYS`/`PRIxVIR`/`PRIxDMA`; `phys_to_dma()`; использований нет | дизассемблер |
| А1.1 | форматы печати адресов → `PRI*`, по каталогам: ядро, VM, libsys, серверы, драйверы | дизассемблер |
| А1.2а | ядро: `copy_phys_*`, отдельные kernel calls `SYS_*PHYS*` и `sys_memset_phys` с отдельным правом; сообщения сразу по §14а; VM (`pagetable.c:1266`) и прочие потребители переходят на них; старый путь «`NONE` = физический» остаётся | полный |
| А1.2б | удалить `struct vir_addr`, `vir_cp_req`/`phys_cp_req`, физический путь `SYS_VIRCOPY` | полный |
| А1.3 | физические адреса в интерфейсах: `vm_map_phys(phys_addr_t)` (25 потребителей), `vm_getphys`, `SVMCTL_PTROOT`/`MAP_PHYS`/`MEMREQ`, `sys_umap` `dst_addr`, `readbios`, `privctl`, `sdevio`; `lapic_addr` — раздельно физический и виртуальный | полный |
| А1.4а | `SYS_UMAP` без гранта в поле адреса (отдельный вызов или поле) + at_wini | полный |
| А1.4б | `buf_ref` в libfsdriver (`call.c:241`) | полный |
| А1.4в | libblockdriver/libbdev (`iovec_s_t`↔`iovec_t`, соглашение `SELF`); tty, pty, rs232, vnd, floppy, memory, tda19988, cat24c256 | полный |
| А1.5 | переименование `vir_bytes`/`phys_bytes`/`*_clicks` по смыслу (адрес / `size_t` / `pfn_t`), по коммиту на подсистему | дизассемблер |
| А1.6 | определения → окончательные (`vir_addr_t` = `uintptr_t`), удаление старых типов, `CLICK_*` → `PAGE_*`, `refcount` → 32 бита | полный |
| А1.7 | `reg_t` = `register_t` (меняется знаковость; `stackframe.h`, `sigcontext`, `mcontext`, ptrace) | полный |
| А1.8 | пробная сборка с `CONFIG_PHYS_ADDR_64`; p64 `scan64.py` чист | сборка |

- [x] **А1.0 — выполнено 2026-10-09, `3218bdcf9`:**
      `minix/include/minix/memtypes.h`, включается из `minix/type.h` (после
      `phys_bytes`/`vir_bytes`/`phys_clicks`); `phys_addr_t` = `phys_bytes`,
      `vir_addr_t` = `vir_bytes`, `dma_addr_t` = `phys_addr_t`, `pfn_t` =
      `phys_clicks`; `PRIxPHYS`/`PRIxVIR` = `"lx"`, `PRIxDMA` = `PRIxPHYS`;
      `phys_to_dma(pa)` — тождество (аргумент устройства — когда появится
      потребитель); `CONFIG_PHYS_ADDR_64` → `#error` до А1.8. Проверка
      (`obj/test-logs/check-A1.0.summary`, сборка с нуля): `hdimage SMP=no`
      603 с, `SMP=yes` 597 с, `sdimage` 388 с; `disasm.sh compare --funcs batch1
      A1.0` — 240 из 242 совпадают, `memory`/`usb_hub` — только данные (шум
      сборки). В `scan64.py` — режим `a16` (определения А1.6 на i386) и
      `PRIxPHYS` = `"llx"` в p64: их новые `-Wformat` — список работ А1.1.
- [x] **А1.1 — выполнено 2026-10-09, `8c457d929`** (`scan64.py` — `6e8238c81`):
      адреса в форматах печати → `PRIxVIR`/`PRIxPHYS`/`PRIxDMA` (63 строки:
      ядро с earm, VM, libexec, is, rs, ipc, procfs, amddev, dec21140A,
      dp8390, dpeth, at_wini, virtio_blk), включая код под `SANITYCHECKS`,
      `LU_DEBUG`, `ELF_DEBUG`, `VERBOSE_DMA` и `#if 0`. Макрос — по объявленному
      типу аргумента (`vir_bytes`/`phys_bytes`), `PRIxDMA` — где физический
      адрес пишется в устройство. Решения владельца: длины и смещения в
      `vir_bytes`/`phys_bytes` (20 мест a16 + отладочные) — в А1.5 вместе с
      `size_t`/`%zu`; `%lX` → строчные `"%" PRIxPHYS` (dp8390, dpeth); новый
      `PRIuPHYS` (`"lu"`) для десятичной печати адреса (`vm/pagetable.c:1224`,
      `ipc/shm.c:237`); `scan64.py` ставит `printf` из `minix/sysutil.h`
      атрибут `__format__` (иначе в `-fno-builtin`-коде без `<stdio.h>` форматы
      не проверяются; `types-audit.md` §2.1), 25 найденных так старых
      несовпадений m32 — отдельным шагом после А1.7. Проверка
      (`obj/test-logs/check-A1.1.summary`, сборка с нуля): `hdimage SMP=no` 597 с,
      `SMP=yes` 607 с, `sdimage` 371 с; `disasm.sh compare --funcs A1.0 A1.1` —
      238 из 242 совпадают, `memory`/`usb_hub` — шум, `dp8390`/`dpeth` — только
      строки `%lX` → `%lx` («функции совпадают»). Пропущенная строка
      `do_safecopy.c:241` внесена после цепочки: `quick` ядра обоих вариантов +
      снимок `A1.1b` — ядро совпадает с `A1.0`; earm — сборка `minix/kernel`.
      `scan64.py --modes m32,p64,a16` → `obj/abi64-scan-A1.1`: a16 — 20
      `-Wformat`, все длины (было 60, с атрибутом 68); p64 — 3 `-Wformat`
      (длины в `phys_bytes`), остальное без изменений.
- [x] **А1.2а — выполнено 2026-10-09** (три коммита по частям ниже). Проверка
      (`obj/test-logs/check-A1.2a.summary`, сборка с нуля): `hdimage SMP=no` 592 с,
      `SMP=yes` 596 с, `sdimage` 387 с, `host-test` PASS (16, 6 TODO), полные
      прогоны 103/103 — однопроцессорное ядро 1 CPU 1387,4 с, SMP-ядро 1 CPU
      1414,2 с, 4 CPU 1571,9 с (эталон 1386,0 / 1413,4 / 1572,6). Дизассемблер
      (`compare --funcs A1.1b A1.2a`): ядро, VM, libsys, RS (`NR_SYS_CALLS`),
      minix-service (имена прав); прочее — сдвиг `__LINE__`.
      Решения владельца (2026-10-09): три номера kernel calls; `SYS_PHYSCOPY` не
      трогать; права `PHYSCOPY` tty и memory убрать сразу. Части (коммитами):
      1. ядро: `copy_phys_vir`/`copy_vir_phys`/`copy_phys_phys`/`memset_phys`
         (`arch/*/memory.c`, поверх `virtual_copy_f`/`vm_memset` с `NONE` — в
         А1.2б без `struct vir_addr`); `do_readbios` на `copy_phys_vir`;
      2. `SYS_COPY_PHYS_VIR`/`SYS_COPY_VIR_PHYS`/`SYS_COPY_PHYS_PHYS`/
         `SYS_MEMSET_PHYS` (58–61, `NR_SYS_CALLS` 62, маска прав та же — 2 слова),
         `do_copy_phys.c`, `do_memset_phys`; сообщения `mess_lsys_krn_sys_copy_phys`,
         `mess_lsys_krn_sys_memset_phys` по §14а (`uint64_t`, проверка, что
         значение помещается); libsys `sys_copy_phys_*`, `sys_memset_phys`
         (сообщение обнуляется); имена прав в `minix-service`; `PHYSCOPY` снят у
         tty и memory в `etc/system.conf` (не вызывали);
      3. VM: `sys_abscopy`, `sys_physcopy(NONE…)`, `sys_vircopy(NONE…)`
         (`pagetable.c` i386/earm), `sys_memset(NONE…)` → новые вызовы. Старый
         путь «`NONE` = физический» больше никем не используется (удаление — А1.2б).
- [x] **А1.2б — выполнено 2026-10-12.** Решение владельца: обработчик
      `SYS_PHYSCOPY` удалить, номер оставить в `com.h` с пометкой «старый путь»;
      в `kernel/system.c` на месте `map()` — комментарий, что увидит вызвавший
      (`ECALLDENIED`, у серверов образа — `EBADREQUEST` «Unused kernel call 16»).
      Ядро (i386, earm): `virtual_copy_f` — пары «endpoint + адрес», `NONE`
      отклоняется; физическая адресация — только внутри `arch/*/memory.c`
      (`copy_f`/`memset_f` с процессом `NULL`); `SYS_VIRCOPY` с `NONE` →
      `EINVAL`, `SYS_MEMSET` с `NONE` → `ESRCH`; `do_copy` (только
      `SYS_VIRCOPY`), `do_trace`, `do_safecopy` переведены. Удалены
      `struct vir_addr`, `vir_cp_req`/`phys_cp_req`, `USE_PHYSCOPY`, libsys
      `sys_physcopy.c`/`sys_abscopy`, имя права `PHYSCOPY` в `minix-service`,
      `struct vir_addr` в abi64. Проверка (`obj/test-logs/check-A1.2b.summary`,
      сборка с нуля): `hdimage SMP=no` 590 с, `SMP=yes` 570 с, `sdimage` 353 с,
      `host-test` PASS (16, 6 TODO), полные прогоны 103/103 — однопроцессорное
      ядро 1 CPU 1381,8 с, SMP-ядро 1 CPU 1414,7 с, 4 CPU 1587,0 с. Дизассемблер
      (`compare --funcs A1.2a A1.2b`): ядро (копирование, `do_copy`, `do_trace`,
      `safecopy`, прочее — `__LINE__`), minix-service, libsys (нет
      `sys_physcopy`); VM не изменился.
- На i386 `uintptr_t` — `unsigned int` (`PRIxPTR "x"`), на earm — `unsigned
  long` (`"lx"`): в А1.6 `PRIxVIR` = `PRIxPTR`.
- `alloc.c` и `vm/arch` в А1 только переименовываются: их замена — А3 и А7
  (`types-audit.md` §8).
- `AC_LOWER4G` — не в А1, а в А3 (решение 5).

## 6. MSG по группам протоколов

| Подшаг | Содержание |
|---|---|
| MSG.0 | правило abi64 «смещения при `-m32` и `-m64` одинаковы, тип ≤ 56 байт» со списком исключений, который только сокращается; объединение с `u8_t size[56]`; помощник сборки обнулённого сообщения |
| MSG.1 | kernel calls (остаток после А1.2–А1.3) |
| MSG.2 | PM |
| MSG.3 | VFS ↔ пользователь |
| MSG.4 | VFS ↔ ФС (с `req_lookup`, `req_peek`) |
| MSG.5 | блочные, символьные и сокетные драйверы |
| MSG.6 | VM |
| MSG.7 | RS, DS, SCHED, MIB, IPC (с `RS_UPDATE`, `VM_RS_CTL_LEN`) |
| MSG.8 | PCI, USB, devman, VirtualBox, IOMMU, TTY (с `BUSC_PCI_RESCAN`, `IOMMU_MAP`, `TTY_FKEY_CONTROL`) |
| MSG.9 | удалить `mess_1…mess_10`; `_ASSERT_MSG_SIZE` — только `sizeof ≤ 56` |

В каждой группе: свои типы запроса и ответа, отправители и получатели, удаление
ручных заполнителей, обнуление; список исключений abi64 сокращается. Проверка —
полная, с `abi64`.

## 7. После А1 и MSG

- **А2/А3** — bootmem и buddy (`memory.md` М2–М3), сразу на типах §9а; в А3 —
  `AC_LOWER4G` и зона `PMF_DMA`.
- **А4** — API данных «на CPU» вместо `cpuid` через `u32_t`, атомарные операции,
  барьеры, проверки спинлоков.
- **Направление Б** — сначала решения по вопросам ARM 1–2 (hard-float, GCC или
  Clang) и разведка вопроса 3 (PSCI в QEMU `orangepi-pc`); затем Б1–Б3.
- Дальше — по `modernization.md`: А6, А7, этап 2.

## 8. Правка документов

Выполнено 2026-10-08.

- [x] `messages.md` §13 — убрать `SCHEDCTL_FLAG_KERNEL` из «кода без вызывающих»;
      перепроверить `VMCTL_I386_INVLPG`.
- [x] `messages.md` §12 — добавить `do_memset`/`VMSUSPEND` и псевдогрант в
      `SYS_UMAP`.
- [x] `messages.md` §14а — расчёт повторяется по таблицам полей; сценарий
      `obj/msgscheme/layout.py` удалён (вернуть в `minix/tests/host/abi64/`, если
      понадобится в MSG.0).
- [x] `handoff.md` — переписать: документы закоммичены, `obj/` пуст, ссылки на
      `layout.py`, отменённая попытка и её уроки, №9 и №10.
- [x] `modernization.md` — фактический порядок (SMP раньше А1–А3, состояние А4/А5),
      подшаги А1/MSG, правило проверки дизассемблером, `AC_LOWER4G` в А3, А2/А3 и
      направление Б после А1 и MSG.
- [x] `types-audit.md` §8, §9а — `-Wformat` при `vir_addr_t` = `uintptr_t` и
      макросы `PRI*`; `AC_LOWER4G` перенесён в А3.
- [x] `arch-i386.md` — `lapic_addr`: физический до включения страничной адресации,
      виртуальный после.
