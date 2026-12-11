# Описание дизайна программного обеспечения (SDD)

Для системы «GitSpectre» (Система инженерного анализа метаданных Git-репозиториев)

Версия 0.5

Подготовил Гурьянов А.С.

БГУИР

11.12.2026

## Оглавление

<!-- TOC -->
* [1. Введение](#1-introduction)
  * [1.1 Назначение документа](#11-document-purpose)
  * [1.2 Область применения](#12-subject-scope)
  * [1.3 Определения, акронимы и сокращения](#13-definitions-acronyms-and-abbreviations)
  * [1.4 Ссылки](#14-references)
  * [1.5 Обзор документа](#15-document-overview)
* [2. Обзор дизайна](#2-design-overview)
  * [2.1 Задачи стейкхолдеров](#21-stakeholder-concerns)
  * [2.2 Выбранные точки зрения](#22-selected-viewpoints)
    * [2.2.1 Контекст](#221-context)
    * [2.2.2 Композиция](#222-composition)
    * [2.2.3 Логическое представление](#223-logical)
    * [2.2.4 Физическое представление](#224-physical)
    * [2.2.5 Структура](#225-structure)
    * [2.2.6 Зависимости](#226-dependency)
    * [2.2.7 Информация](#227-information)
    * [2.2.8 Интерфейс](#228-interface)
    * [2.2.9 Взаимодействие](#229-interaction)
    * [2.2.10 Алгоритм](#2210-algorithm)
    * [2.2.11 Динамика состояний](#2211-state-dynamics)
    * [2.2.12 Параллелизм](#2212-concurrency)
    * [2.2.13 Паттерны](#2213-patterns)
    * [2.2.14 Развёртывание](#2214-deployment)
    * [2.2.15 Ресурсы](#2215-resources)
* [3. Проектные представления и каталог требований](#3-design-views)
  * [3.1 Каталог функциональных возможностей, приоритеты и итерации](#31-features-priorities)
  * [3.2 Архитектурные компоненты (Views)](#32-architectural-views)
* [4. Архитектурные решения (ADR)](#4-decisions)
* [5. Приложения](#5-appendixes)
<!-- TOC -->

## История изменений

| Name | Date | Reason For Changes | Version |
|------|------|--------------------|---------|
| Гурьянов А.С. | 29.10.2026 | Начальная редакция SDD по стандарту IEEE 1016-2009. Первоначальный скоуп F-01..F-09, оценка 304 ч. | 0.1 |
| Гурьянов А.С. | 02.11.2026 | Корректировка плана: откладывание F-09 в бэклог, декомпозиция на 3 спринта по 2 недели. | 0.2 |
| Гурьянов А.С. | 04.11.2026 | Согласованный план: добавление фичи F-10 (GitLab API), подключение Junior-разработчика, фиксация дедлайна 6 недель. | 0.3 |
| Гурьянов А.С. | 29.11.2026 | Моделирование динамического поведения на языке UML: добавлены диаграммы Use Case, Activity, State Machine и Sequence (PlantUML), ссылки на глоссарий и дополнительные спецификации. | 0.4 |
| Гурьянов А.С. | 11.12.2026 | ЛР №6: моделирование статической структуры системы на языке UML (диаграммы Class, Component и Deployment в формате Visio и PlantUML/PNG), синхронизация SDD и ADR-0005. | 0.5 |

---

## 1. Введение {#1-introduction}

### 1.1 Назначение документа {#11-document-purpose}

Настоящее Описание дизайна программного обеспечения (Software Design Description, SDD) специфицирует архитектурное устройство, внутреннюю структуру подсистем, интерфейсы взаимодействия, структуры данных, математические алгоритмы и модель параллелизма настольного приложения **«GitSpectre»**.

Документ разработан в соответствии с международным стандартом **IEEE 1016-2009** и развивает спецификацию требований к ПО (SRS), выступая прямым мостом между системными требованиями и их практической программной реализацией на языке C++ / Qt 6.

Документ предназначен для:
- **Архитектора и ведущих C++ инженеров:** проектирование ключевых модулей, обеспечение инварианта *Zero-Code Inspection* и контроль производительности;
- **Junior C++ разработчиков:** реализация графических экранов Qt Widgets и подсистемы генерации отчётов без риска дестабилизации аналитического ядра;
- **Инженеров QA:** разработка модульных, интеграционных и нагрузочных тестов;

### 1.2 Область применения {#12-subject-scope}

Система «GitSpectre» (версия 0.3) представляет собой автономный настольный программный комплекс для глубокого аналитического аудита процессов разработки ПО на основе метаданных репозиториев Git.

**В область проектирования системы входит:**
1. Подсистема гибридного сбора метаданных (`Ingestion Engine`): локальный парсер `.git` на базе `libgit2` / CLI и сетевой клиент REST API для GitHub и GitLab;
2. Аналитическое ядро (`Analytics Engine`): математический расчёт коэффициента незаменимости участников (*Bus Factor*), выявление ночных переработок (*Crunch Heatmap 24/7*), поиск стагнирующих веток и задержек Pull/Merge Requests, оценка качества комментариев коммитов;
3. Графический интерфейс (`Presentation Layer`): настольный интерактивный интерфейс Qt 6, обеспечивающий аппаратную перерисовку графиков с откликом менее 100 мс;
4. Подсистема отчётности (`Reporting Engine`): компиляция автономных отчётов аудита в форматах HTML (со встроенными стилями и векторными SVG-графиками) и структурированного JSON.

**В границы продукта НЕ входит:**
- Синтаксический и семантический анализ файлов исходного кода (AST, линтеры);
- Внесение изменений в репозитории пользователей (приложение работает исключительно в режиме *Read-Only*).

### 1.3 Определения, акронимы и сокращения {#13-definitions-acronyms-and-abbreviations}

| Term | Definition |
|------|------------|
| **ADR** | Architectural Decision Record — протокол фиксации значимого архитектурного решения. |
| **API** | Application Programming Interface — интерфейс прикладного программирования. |
| **Bus Factor** | Числовой показатель риска потери критических знаний при выбывании ключевых разработчиков. |
| **Code Churn** | Суммарное количество добавленных и удалённых строк кода за анализируемый период. |
| **libgit2** | Переносимая чистая C-библиотека реализации базовых механизмов и структур Git. |
| **PAT** | Personal Access Token — персональный токен авторизации в REST API GitHub/GitLab. |
| **QThread / Worker** | Архитектурный паттерн асинхронного выполнения задач в Qt с изоляцией от потока GUI. |
| **SDD** | Software Design Description — описание дизайна системы по стандарту IEEE 1016-2009. |
| **SRS** | Software Requirements Specification — спецификация требований к ПО по ISO/IEC/IEEE 29148. |
| **Zero-Code Inspection** | Архитектурный инвариант безопасности: система принципиально не читает содержимое файлов. |

### 1.4 Ссылки {#14-references}

1. **IEEE 1016-2009** — Standard for Information Technology — Systems Design — Software Design Descriptions *(Нормативный)*.
2. **ISO/IEC/IEEE 29148:2018** — Systems and software engineering — Requirements engineering *(Нормативный)*.
3. **SRS GitSpectre v0.1** — [`srs/srs-template.md`](../srs/srs-template.md) *(Нормативный)*.
4. **Глоссарий проекта** — [`srs/glossary.md`](../srs/glossary.md) *(Справочный)*.
5. **Дополнительные спецификации** — [`srs/supplementary-specs.md`](../srs/supplementary-specs.md) *(Нормативный)*.
6. **Диаграммы поведения UML (PlantUML / Visio)** — [`sdd/uml/use_case.puml`](uml/use_case.puml) *(Нормативный)*.
7. **libgit2 API Specification** — `https://libgit2.org/docs/` *(Справочный)*.
8. **Qt 6 Framework Documentation** — `https://doc.qt.io/qt-6/` *(Справочный)*.

### 1.5 Обзор документа {#15-document-overview}

Раздел 2 подробно раскрывает архитектурный дизайн через полную систему из 15 точек зрения (Viewpoints). Раздел 3 содержит каталог функциональных возможностей с приоритетами от 10 до 50, распределением по спринтам и описанием проектных представлений. Раздел 4 агрегирует архитектурные протоколы решений ADR, раздел 5 приводит графические приложения.

---

## 2. Обзор дизайна {#2-design-overview}

### 2.1 Задачи стейкхолдеров {#21-stakeholder-concerns}

| Стейкхолдер | Ключевая потребность / Опасение | Архитектурный механизм адресации |
|---|---|---|
| **Заказчик (CTO / Бизнес)** | Контроль сроков, бюджета, гарантия ненарушения NDA и коммерческой тайны. | Точки зрения Context, Structure, Security: строгий инвариант Zero-Code Inspection. |
| **Ведущий разработчик (Senior)** | Производительность на больших графах коммитов (10 000+), слабая связанность модулей. | Точки зрения Composition, Algorithm, Concurrency: асинхронное C++ ядро, парсер libgit2. |
| **Младший разработчик (Junior)** | Простота реализации изолированных экранов и генераторов отчётов без риска сломать ядро. | Точки зрения Logical, Interface, Patterns: архитектура MVC, типизированные DTO-модели. |
| **Пользователь (Тимлид)** | Мгновенный отклик интерфейса, отсутствие зависаний при фильтрации и сканировании. | Точки зрения Concurrency, Resources: вынос парсинга в фоновый Worker-поток `QThread`. |

---

### 2.2 Выбранные точки зрения {#22-selected-viewpoints}

#### 2.2.1 Контекст (Context Viewpoint)
Система GitSpectre функционирует как автономный настольный клиент на рабочей станции пользователя. Внешними источниками данных выступают локальная файловая система (каталог `.git`) и удалённые сервисы GitHub и GitLab по протоколу HTTPS. Выходными артефактами являются визуальное представление в GUI и экспортируемые файлы `audit_report.html` и `audit_report.json`.

```
           ┌──────────────────────┐         ┌──────────────────────┐
           │   Local Filesystem   │         │ Remote GitHub/GitLab │
           │   (Path to .git)     │         │   (REST API v3/v4)   │
           └──────────┬───────────┘         └──────────┬───────────┘
                      │ Local read (libgit2)           │ HTTPS TLS 1.3 (PAT)
                      ▼                                ▼
┌────────────────────────────────────────────────────────────────────────┐
│                        GitSpectre Desktop Client                       │
│    [ Ingestion Engine ] ──> [ Analytics Engine ] ──> [ Qt 6 GUI View ]  │
└──────────────────────────────────────┬─────────────────────────────────┘
                                       │ Export
                                       ▼
                     ┌──────────────────────────────────┐
                     │ Standalone HTML / JSON / PDF Doc │
                     └──────────────────────────────────┘
```

Границы системы, действующие лица (Пользователь, Локальный Git, Cloud REST API) и варианты использования (`UC-01`..`UC-09`) с отношениями включения (`<<include>>`) и расширения (`<<extend>>`) формализованы в UML-модели [`sdd/uml/use_case.puml`](uml/use_case.puml).

![UML Use Case Diagram](uml/use_case.png)
*Рисунок 2.0 – Диаграмма вариантов использования (Use Case Diagram) системы GitSpectre*

#### 2.2.2 Композиция (Composition Viewpoint)
Система декомпозирована на две главные подсистемы (`<<subsystem>>`) — **`PresentationTier`** (слой представления и управления сессией) и **`AnalyticsIngestionCore`** (ядро сбора метаданных, аналитики и отчётности), охватывающие 4 слабосвязанных слоя (Tiers):
1. **Слой представления (`PresentationTier`):** компоненты `:MainWindow` (интерфейс экрана `Desktop GUI`), `:Dashboard & Heatmap` (отображение сводных метрик и теплокарты 7×24) и `:AnalysisWorker` (асинхронная координация фонового анализа);
2. **Слой адаптеров источников (`Ingestion Tier`):** `:LocalGitReader` (локальный каталог `.git`) и `:CloudApiClient` (облачный REST API GitHub/GitLab), взаимодействующие со встроенным фильтром `:ZeroCodeGuard`;
3. **Слой бизнес-логики (`Analytics Tier`):** `:AnalyticsEngine` (расчёт Bus Factor, матрицы переработок 7×24, выявление заброшенных веток и узких мест);
4. **Слой отчётности (`Reporting Tier`):** `:ReportExporter` (формирование автономных отчётов HTML и JSON).

Межподсистемное и внутреннее взаимодействие компонентов строго изолировано через порты и разъёмные интерфейсы («шарик-гнездо»): `IIngestionService`, `IAnalyticsEngine`, `IReportExporter` и внутренние интерфейсы к `:ZeroCodeGuard` / `:Dashboard & Heatmap`:

![UML Component Diagram](uml/component_diagram.png)
*Рисунок 2.1 – Диаграмма компонентов и интерфейсов системы GitSpectre (исходник: [uml/component_diagram.puml](uml/component_diagram.puml))*

#### 2.2.3 Логическое представление (Logical Viewpoint)
Статическая логическая структура классов, интерфейсов и DTO-структур системы:
- **Контроль и представление:** `MainWindow` (агрегирует `AnalysisWorker` и `RepositoryMetrics`, использует `IReportExporter`), `AnalysisWorker` (использует `IIngestionService`, `IAnalyticsEngine` и `RepositoryMetrics`);
- **Абстрактные интерфейсы (`<<interface>>`):** `IIngestionService`, `IAnalyticsEngine`, `IReportExporter`;
- **Классы реализации:** `LocalGitReader` и `CloudApiClient` (реализуют `IIngestionService`, используют `ZeroCodeGuard`), `ZeroCodeGuard` (формирует очищенные объекты `CommitMetadata` по связи `<<creates>>`), `AnalyticsEngine` (реализует `IAnalyticsEngine`, использует `CommitMetadata`), `ReportExporter` (реализует `IReportExporter`, использует `RepositoryMetrics`);
- **Структуры данных (`<<struct>>`):**
  - `CommitMetadata`: `hash`, `author`, `email`, `timestamp`, `message`, `insertions`, `deletions`, методы `isMerge()` и `totalChurn()`;
  - `RepositoryMetrics`: `totalCommits`, `activeContributors`, `busFactor`, `crunchRate`, матрица активности `heatmap : int[7][24]`, список неактивных веток `staleBranches : List<BranchInfo>` и список предупреждений `alerts : List<RiskAlert>`.

![UML Class Diagram](uml/class_diagram.png)
*Рисунок 2.2 – Диаграмма классов системы GitSpectre (исходник: [uml/class_diagram.puml](uml/class_diagram.puml))*

#### 2.2.4 Физическое представление (Physical Viewpoint)
Приложение разворачивается локально на рабочей станции пользователя в виде переносимого пакета без промежуточного сервера приложений:
- **Целевая платформа:** ОС Windows 10/11 или Linux (x86_64).
- **Пакет развёртывания:** `gitspectre_portable`, содержащий каталог конфигурации `config` (`rules.conf`, сессионный буфер `session_cache.mem` в ОЗУ) и каталог бинарных файлов `bin & libs` (`gitspectre.bin`, `ingestion.lib`, `analytics.lib`, `report-builder.lib`).
- **Выходные файлы и источники:** отчёты сохраняются в каталог `exports` (`audit_report.html`, `audit_report.json`); чтение метаданных осуществляется через локальный процесс `git (CLI Read-Only)` к `.git/` либо по HTTPS / TLS 1.3 к REST API v3 / v4 (GitHub / GitLab).

#### 2.2.5 Структура (Structure Viewpoint)
Внутренняя компоновка подсистемы сбора данных:
```
┌───────────────────────────────────────────────────────────────┐
│                    IngestionSubsystem                         │
│                                                               │
│   ┌─────────────────────┐          ┌──────────────────────┐   │
│   │   LocalGitReader    │          │  RemoteRestClient    │   │
│   └──────────┬──────────┘          └──────────┬───────────┘   │
│              │                                │               │
│              ▼                                ▼               │
│     ┌───────────────────────────────────────────────┐         │
│     │            ZeroCodeConstraintGuard            │         │
│     │  (пропускает ТОЛЬКО метаданные коммитов,      │         │
│     │   блокирует чтение блобов содержимого файлов) │         │
│     └───────────────────────┬───────────────────────┘         │
│                             │                                 │
│                             ▼                                 │
│                  CommitMetadataVectorStream                   │
└───────────────────────────────────────────────────────────────┘
```

#### 2.2.6 Зависимости (Dependency Viewpoint)
Направленность связей строго однонаправленная (согласно принципам Clean Architecture):
- `Presentation Layer` зависит от `Analytics Layer` и `Data Models`;
- `Analytics Layer` зависит **исключительно** от `Data Models` и стандартной библиотеки C++ (STL);
- `Analytics Layer` **не имеет никаких зависимостей** от подсистемы `QtWidgets`, что обеспечивает возможность 100% покрытия unit-тестами в консольном режиме;
- `Ingestion Layer` зависит от `libgit2`, `QtNetwork` и `Data Models`.

#### 2.2.7 Информация (Information Viewpoint)
Система использует архитектуру бессерверного конвейера данных в оперативной памяти (In-Memory Processing Pipeline):
1. **Загрузка:** сырые структуры логов преобразуются в непрерывный поток объектов `CommitMetadata`;
2. **Индексация:** строится хэш-таблица `QHash<QString, ContributorProfile>` для быстрого доступа по авторам;
3. **Хранение секретов:** токен доступа PAT шифруется в памяти на время сессии и физически затирается нулями при закрытии приложения (`SecureZeroMemory`);
4. На жесткий диск пользователя никакие промежуточные базы данных не записываются (Zero Disk Footprint).

#### 2.2.8 Интерфейс (Interface Viewpoint)
Подсистемы взаимодействуют через три абстрактных программных контракта:
```cpp
class IIngestionService {
public:
    virtual ~IIngestionService() = default;
    virtual List<CommitMetadata> fetchCommits(const SourceConfig& config) = 0;
    virtual List<BranchInfo> fetchBranches(const SourceConfig& config) = 0;
};

class IAnalyticsEngine {
public:
    virtual ~IAnalyticsEngine() = default;
    virtual RepositoryMetrics analyze(const List<CommitMetadata>& commits,
                                      const List<BranchInfo>& branches) = 0;
};

class IReportExporter {
public:
    virtual ~IReportExporter() = default;
    virtual bool exportHtml(const RepositoryMetrics& metrics, const String& path) = 0;
    virtual bool exportJson(const RepositoryMetrics& metrics, const String& path) = 0;
};
```

#### 2.2.9 Взаимодействие и потоки активностей (Interaction & Activity Viewpoint)
Динамическое взаимодействие объектов и потоки операций во времени смоделированы в стиле диаграмм Visio/UML (`sdd/uml/sequence.puml` и `sdd/uml/activity.puml`):

- **Диаграмма последовательности (Sequence Diagram):** иллюстрирует жизненный цикл асинхронного анализа: Пользователь нажимает `«Analyze»`, `MainWindow` передаёт задачу `AnalysisWorker` (`startAnalysis(sourceConfig)`), после чего `IngestionService` в альтернативном блоке `alt` выполняет либо локальный сбор `git log --numstat(ZeroCodeGuard)`, либо запрос `HTTPS GET /commits + PAT (ZeroCodeGuard)`. Далее `AnalyticsEngine` рассчитывает метрики (`analyze(commits)`), `AnalysisWorker` отправляет асинхронный сигнал `analysisFinished(metrics) «signal»` в `MainWindow`, пользователь подтверждает экспорт, а `ReportExporter` сохраняет файл отчёта.

![UML Sequence Diagram](uml/sequence.png)
*Рисунок 2.3 – Диаграмма последовательности асинхронного анализа и экспорта отчёта (исходник: [uml/sequence.puml](uml/sequence.puml))*

- **Диаграмма активности (Activity Diagram):** отражает пошаговую логику работы приложения от открытия главного окна и выбора источника (ветвление `Выбран локальный каталог .git?`), проверки валидности каталога `.git` / ответа Cloud API с обработкой ошибок пути и сети, фильтрации `ZeroCodeGuard` и расчёта метрик до отображения дашборда и экспорта автономного отчёта.

![UML Activity Diagram](uml/activity.png)
*Рисунок 2.4 – Диаграмма активности сценария аудита репозитория (исходник: [uml/activity.puml](uml/activity.puml))*

#### 2.2.10 Алгоритм (Algorithm Viewpoint)

##### 1. Алгоритм расчёта Bus Factor:
Вход: список коммитов $C = \{c_1, c_2, \dots, c_n\}$ за выбранный период дат.
1. Инициализировать ассоциативный массив объёма правок: $\text{churnByAuthor}: \text{Author} \to \text{uint64}$.
2. Для каждого коммита $c \in C$:
   $$\text{churnByAuthor}[c.\text{author}] \mathrel{+}= (c.\text{insertions} + c.\text{deletions})$$
3. Вычислить суммарный объём правок: $S_{\text{total}} = \sum \text{churnByAuthor}[a]$.
4. Отсортировать авторов по убыванию доли правок: $a_1, a_2, \dots, a_m$, где $\text{churn}(a_1) \ge \text{churn}(a_2) \ge \dots$
5. Найти минимальное $K \in [1, m]$, такое что:
   $$\frac{\sum_{i=1}^{K} \text{churn}(a_i)}{S_{\text{total}}} \ge 0.65 \quad (65\%)$$
6. Значение $K$ признаётся индексом **Bus Factor**. Если $K \le 2$, формируется предупреждение высокого риска.

##### 2. Алгоритм классификации переработок (Crunch Matrix 7×24):
1. Инициализировать матрицу $M[7][24] = 0$ (дни недели $\times$ часы суток).
2. Для каждого коммита определить локальное время коммитера: $d = \text{dayOfWeek}(c.\text{timestamp}), h = \text{hourOfDay}(c.\text{timestamp})$.
3. Инкрементировать ячейку: $M[d][h] \mathrel{+}= 1$.
4. Вычислить долю внеурочных коммитов:
   $$\text{CrunchRate} = \frac{\sum_{d \in \{\text{Sat, Sun}\}} \sum_h M[d][h] + \sum_{d \in \text{Mon..Fri}} \sum_{h \in [22..23] \cup [0..6]} M[d][h]}{|C|} \times 100\%$$

#### 2.2.11 Динамика состояний (State Dynamics Viewpoint)
Жизненный цикл сессии анализа представлен в виде конечного автомата UML (`sdd/uml/state_machine.puml`), описывающего переходы между состояниями `Idle`, `ValidatingSource`, `FetchingCloudAPI`, `ParsingLocalGit`, `CalculatingMetrics`, `Displaying`, `Exporting`, `Saved` и `Error`:

![UML State Machine Diagram](uml/state_machine.png)
*Рисунок 2.5 – Диаграмма состояний жизненного цикла сессии GitSpectre (исходник: [uml/state_machine.puml](uml/state_machine.puml))*

#### 2.2.12 Параллелизм (Concurrency Viewpoint)
Для выполнения нефункционального требования **REQ-PERF-003** (отклик UI < 100 мс) взаимодействие потоков организовано по модели **Active Object / Worker Thread**:
- **Поток GUI (Main Event Loop):** отвечает исключительно за обработку сигналов ОС, пользовательский ввод, масштабирование теплокарты и плавную анимацию (60 FPS);
- **Рабочий поток (`QThread worker`):** осуществляет системные вызовы ввода-вывода (чтение диска, сокеты HTTPS) и нагруженные математические циклы;
- Передача результатов между потоками производится исключительно через потокобезопасные очереди событий `Qt::QueuedConnection` без применения глобальных блокировок (`mutex-free boundary`).

#### 2.2.13 Паттерны (Patterns Viewpoint)
- **Model-View-ViewModel (MVVM):** разделение агрегированных структур данных метрик и их визуального отображения в графических виджетах Qt;
- **Strategy Pattern:** абстрагирование механизма получения метаданных (переключение между локальным чтением `LocalGitReader` и облачным клиентом `CloudApiClient` для GitHub/GitLab REST API под единым контрактом `IIngestionService`);
- **Observer Pattern:** реактивное обновление интерфейсных компонентов при поступлении сигналов о завершении расчётов;
- **Guard Pattern (`ZeroCodeGuard`):** контроль доступа к объектам репозитория, отсекающий доступ к содержимому исходного кода на уровне структур метаданных.

#### 2.2.14 Развёртывание (Deployment Viewpoint)
- **Узел рабочей станции (`<<device>> Рабочая станция пользователя (Windows 10/11 / Linux x86_64)`):** включает среду выполнения `<<executionEnvironment>> Операционная система и десктопная среда выполнения`, где размещён переносимый пакет `<<artifact>> gitspectre_portable` с каталогами `<<folder>> config` (`<<deploymentSpec>> rules.conf`, `<<file>> session_cache.mem`) и `<<folder>> bin & libs` (`<<executable>> gitspectre.bin`, `<<library>> ingestion.lib`, `<<library>> analytics.lib`, `<<library>> report-builder.lib`), а также каталог `<<folder>> exports` (`audit_report.html`, `audit_report.json`).
- **Внешние узлы и каналы связи:** `<<executionEnvironment>> Локальная среда Git (FS / CLI)` с артефактами `git (CLI Read-Only)` и `.git/ (HEAD, refs, objects)` подключена по `Local Process IPC (Metadata Only, Read-Only)`; `<<device>> Облачный сервер (GitHub / GitLab Cloud)` со шлюзом `HTTPS API Gateway` и артефактом `REST API v3 / v4 (JSON Commit Metadata)` — по каналу `HTTPS / TLS 1.3 (PAT Token Auth)`.
- **Манифестация компонентов (`<<manifest>>`):** исполняемый файл `gitspectre.bin` манифестирует компонент `PresentationTier`; библиотеки `ingestion.lib` и `analytics.lib` — компонент `AnalyticsIngestionCore`; библиотека `report-builder.lib` — компонент `ReportExporter` (связанные между собой разъёмными интерфейсами `IIngestionService / IAnalyticsEngine` и `IReportExporter`).

![UML Deployment Diagram](uml/deployment_diagram.png)
*Рисунок 2.6 – Диаграмма развёртывания и артефактов системы GitSpectre (исходник: [uml/deployment_diagram.puml](uml/deployment_diagram.puml))*

#### 2.2.15 Ресурсы (Resources Viewpoint)
- **Оперативная память:** ограничение пикового потребления до 250 МБ (REQ-PERF-002). Для репозитория на 10 000 коммитов средний расход составляет ~85 МБ ОЗУ за счёт хранения только легковесных структур метаданных.
- **Сетевые сокеты:** не более 4 одновременных параллельных HTTP/2 соединений к REST API для предотвращения срабатывания серверных механизмов защиты от DoS (Rate Limiting).
- **Файловые дескрипторы:** закрытие дескрипторов `.git` сразу после считывания заголовка коммита.

---

## 3. Проектные представления и каталог требований {#3-design-views}

### 3.1 Каталог функциональных возможностей, приоритеты и итерации {#31-features-priorities}

Функционал ранжирован по шкале от **10 (наивысший приоритет)** до **50 (минимальный приоритет)** с распределением по спринтам и разработчикам:

| ID фичи | Название функционала | Приоритет (Scale 10–50) | Итерация | Исполнитель | Трудозатраты | Статус |
|---|---|---|---|---|---|---|
| **F-01** | **Local Git Ingestion Engine** | **10 (Critical)** | Спринт 1 | Senior | 40 ч | Базовый MVP |
| **F-02** | **24/7 Crunch & Overtime Detector** | **10 (Critical)** | Спринт 1 | Senior | 32 ч | Базовый MVP |
| **F-03** | **Bus Factor & Churn Analyzer** | **20 (High)** | Спринт 2 | Senior | 32 ч | В плане |
| **F-04** | **Desktop Qt 6 GUI Dashboard** | **20 (High)** | Спринт 2 | Junior + Senior | 48 ч | В плане |
| **F-05** | **Cloud GitHub REST API Ingestion** | **20 (High)** | Спринт 3 | Senior | 32 ч | В плане |
| **F-06** | **Bottlenecks & Stale Branches Scanner** | **30 (Medium)** | Спринт 2 | Senior | 24 ч | В плане |
| **F-07** | **Standalone HTML & JSON Exporter** | **30 (Medium)** | Спринт 3 | Junior | 32 ч | В плане |
| **F-08** | **Commit Message Hygiene Evaluator** | **40 (Low)** | Спринт 3 | Junior | 16 ч | В плане |
| **F-09** | **Vector PDF Report Exporter** | **50 (Optional)** | Бэклог | — | 40 ч | Отложено |
| **F-10** | **Cloud GitLab API & Merge Requests** | **20 (High)** | Спринт 3 | Senior | 36 ч | Добавлено |

---

### 3.2 Архитектурные компоненты (Views) {#32-architectural-views}

#### VIEW-01: Модуль сбора данных (Ingestion Subsystem)
- **ID:** VIEW-INGEST-01
- **Title:** Подсистема сбора и нормализации метаданных
- **Viewpoint:** Composition / Concurrency
- **Representation:** Классы `LocalGitReader`, `GitHubRestClient`, `GitLabRestClient`.
- **More Information:** Реализует требования `REQ-FUNC-001`, `REQ-FUNC-002`. Обеспечивает инвариант Zero-Code Inspection.

#### VIEW-02: Модуль аналитики (Analytics Subsystem)
- **ID:** VIEW-ANALYTICS-01
- **Title:** Процессор расчёта инженерных рисков и метрик
- **Viewpoint:** Algorithm / Logical
- **Representation:** Классы `BusFactorCalculator`, `WorkPatternAnalyzer`, `BottleneckScanner`.
- **More Information:** Реализует требования `REQ-FUNC-003`, `REQ-FUNC-004`, `REQ-FUNC-005`, `REQ-FUNC-006`. Полная изоляция от подсистемы UI.

#### VIEW-03: Модуль пользовательского интерфейса (Presentation Subsystem)
- **ID:** VIEW-UI-01
- **Title:** Графический дашборд визуализации на базе Qt 6
- **Viewpoint:** Interface / State Dynamics
- **Representation:** Классы `GitSpectreMainWindow`, `HeatmapWidget`, `KPISummaryPanel`, `RiskAlertsList`.
- **More Information:** Реализует требования `REQ-INT-001` .. `REQ-INT-006`. Поддерживает аппаратную отрисовку матрицы 7×24 и реактивное обновление без подвисаний.

#### VIEW-04: Модуль экспорта отчётности (Reporting Subsystem)
- **ID:** VIEW-REPORT-01
- **Title:** Генератор автономных аналитических отчётов
- **Viewpoint:** Information / Deployment
- **Representation:** Классы `HtmlReportGenerator`, `JsonReportSerializer`.
- **More Information:** Реализует требование `REQ-FUNC-007`. Формирует автономный HTML-документ со встроенными inline CSS и SVG графиками, открывающийся в любом браузере без сети.

---

## 4. Архитектурные решения (ADR) {#4-decisions}

Ключевые решения зафиксированы в репозитории в директории `adr/`:
1. **[ADR-0001: Выбор языка C++20 и библиотеки Qt 6](../adr/adr-template.md#adr-0001):** отказ от Electron в пользу высокой производительности, экономии ОЗУ (<250 МБ) и автономной работы.
2. **[ADR-0002: Архитектурный инвариант Zero-Code Inspection](../adr/adr-template.md#adr-0002):** сбор исключительно служебных заголовков Git без считывания кодовой базы.
3. **[ADR-0003: Асинхронная многопоточная модель на базе QThread Worker](../adr/adr-template.md#adr-0003):** вынос операций ввода-вывода в фоновый поток для гарантии отклика UI < 100 мс.
4. **[ADR-0004: Механизмы построения и связи компонентов (Signals/Slots, Strategy, Guard)](../adr/adr-template.md#adr-0004):** обоснование межмодульного взаимодействия в UML-диаграммах последовательности, активности и состояний.
5. **[ADR-0005: Механизмы построения статической структуры (Разделение подсистем, Интерфейсы и Развёртывание)](../adr/adr-template.md#adr-0005):** обоснование декомпозиции на подсистемы `PresentationTier` и `AnalyticsIngestionCore`, контрактных интерфейсов (`IIngestionService`, `IAnalyticsEngine`, `IReportExporter`) и схемы физического развёртывания в UML-диаграммах классов, компонентов и развёртывания.

---

## 5. Приложения {#5-appendixes}

- Отдельный глоссарий проекта (таблица): [`srs/glossary.md`](../srs/glossary.md)
- Дополнительные спецификации проекта: [`srs/supplementary-specs.md`](../srs/supplementary-specs.md)
- Исходные тексты UML-диаграмм динамики (PlantUML): [`use_case.puml`](uml/use_case.puml), [`activity.puml`](uml/activity.puml), [`state_machine.puml`](uml/state_machine.puml), [`sequence.puml`](uml/sequence.puml)
- Графические рендеры UML-диаграмм динамики: [`use_case.png`](uml/use_case.png), [`activity.png`](uml/activity.png), [`state_machine.png`](uml/state_machine.png), [`sequence.png`](uml/sequence.png)
- Исходные тексты UML-диаграмм статики (PlantUML): [`class_diagram.puml`](uml/class_diagram.puml), [`component_diagram.puml`](uml/component_diagram.puml), [`deployment_diagram.puml`](uml/deployment_diagram.puml)
- Графические рендеры UML-диаграмм статики: [`class_diagram.png`](uml/class_diagram.png), [`component_diagram.png`](uml/component_diagram.png), [`deployment_diagram.png`](uml/deployment_diagram.png)
- Диаграмма трассируемости требований SysML v2: [`srs/images/sysmlv2_requirements.png`](../srs/images/sysmlv2_requirements.png)
- Прототип интерфейса пользователя (мокап): [`srs/images/gui_mockup_main.png`](../srs/images/gui_mockup_main.png)
- Диаграмма декомпозиции интерфейса SysML v2: [`srs/images/sysmlv2_gui_architecture.png`](../srs/images/sysmlv2_gui_architecture.png)
