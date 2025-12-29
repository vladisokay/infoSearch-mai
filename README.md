# InfoSearch 

Учебный проект по дисциплине **«Информационный поиск»**:
- **Python‑краулер** собирает HTML‑страницы из источников (Habr + Linux.org.ru) и сохраняет их в **MongoDB**.
- **C++ индексатор** строит **булев индекс** и генерирует статистику **Закона Ципфа**.
- Есть **WEB‑интерфейс** (порт **8080**) и **CLI** для булевого поиска.

> WEB: http://localhost:8080

---

## Быстрый старт (Docker)

Требования: Docker Desktop (Windows)

### 1) Сборка образов
```bash
docker compose build
```

### 2) Запуск MongoDB
```bash
docker compose up -d mongo
```

### 3) (Опционально) Сбор корпуса краулером
Запуск краулера как одноразовой задачи:
```bash
docker compose --profile crawler run --rm crawler
```

Краулер читает конфиг `crawler/config.docker.yaml` (внутри Docker используется URI `mongodb://mongo:27017/`).

### 4) Построение индекса
Полный корпус:
```bash
docker compose --profile tools run --rm indexer
```

С ограничением по числу документов (пример для замеров):
```bash
docker compose --profile tools run --rm indexer --limit 1000
```

После этого в volume `index_data` появятся:
- `/data/index.bin`
- `/data/zipf.csv`

### 5) Запуск WEB‑сервиса
```bash
docker compose up -d web
```

http://localhost:8080

### 6) CLI‑поиск
```bash
docker compose --profile tools run --rm cli
```
Дальше вводи запросы в stdin (обычно по одному запросу на строку).

---

## Язык запросов (булев поиск)

Поддерживаются:
- `and`, `or`, `not`
- круглые скобки `(...)`

Приоритет: `not` > `and` > `or`.

Примеры:
- `linux and docker`
- `chatgpt and not deepseek`
- `(linux or windows) and (rust and not python)`

Для WEB запрос передаётся как параметр `q`:
- http://localhost:8080/search?q=chatgpt+and+not+deepseek

---

## Как импортировать уже существующий корпус в Docker‑Mongo

Если документы есть в локальной MongoDB (например, ты видишь их в MongoDB Compass на `localhost:27017`), а внутри контейнера `ir-mongo` пусто — нужно **dump/restore**.

### Dump (с хоста)
```bash
mongodump --uri "mongodb://localhost:27017/mai_ir_crawler" --collection documents --out dump
```

### Restore (в контейнер)
```bash
docker exec -it ir-mongo mkdir -p /dump
docker cp .\dump\mai_ir_crawler ir-mongo:/dump/mai_ir_crawler
docker exec -it ir-mongo mongorestore --drop --db mai_ir_crawler /dump/mai_ir_crawler
```

Проверка:
```bash
docker exec -it ir-mongo mongosh --quiet --eval "db.getSiblingDB('mai_ir_crawler').documents.estimatedDocumentCount()"
```

---

## Структура репозитория

- `crawler/` — Python‑краулер + конфиги
- `search/` — C++ индексатор, CLI и WEB
- `docker-compose.yml` — запуск сервисов
- `docs/` — отчёт и скриншоты

---


