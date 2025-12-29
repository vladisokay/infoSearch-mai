# IR crawler (Habr + Linux.org.ru)

## Что делает
- Берёт **единственный аргумент**: путь до `yaml`-конфига.
- Скачивает страницы с **habr.com** и **linux.org.ru** (в рамках правил из конфига).
- Кладёт в MongoDB документы с полями:
  - `url` — нормализованный URL;
  - `raw_html` — «сырой» HTML (хранится для контентных страниц);
  - `source` / `source_name` — название источника (`habr` или `linux_org_ru`);
  - `crawl_date` — Unix time stamp последней обкачки.
- Можно остановить в любой момент (`Ctrl+C`) — при следующем запуске продолжит с того места (очередь URL хранится в MongoDB).
- Переобходит уже известные URL раз в `re_crawl_interval_sec` и обновляет документ **только если он изменился** (ETag/Last-Modified + hash).

## Запуск

### 1) Поднять MongoDB
```bash
cd ir_crawler
docker compose up -d
```

### 2) Установить зависимости
```bash
python -m venv .venv
# Windows: .venv\\Scripts\\activate
# Linux/macOS:
source .venv/bin/activate

pip install -r requirements.txt
```

### 3) Настроить конфиг
Откройте `config.yaml` и:
- укажите контакт в `logic.user_agent`;
- при необходимости увеличьте `base_delay_sec`;
- при необходимости поставьте `max_pages_total`.

### 4) Запуск
```bash
python main.py config.yaml
```

## Как проверить, что данные пишутся
В MongoDB появятся 2 коллекции:
- `url_frontier` — очередь URL и статусы (`pending/processing/done/failed_*`);
- `documents` — сохранённые документы.

Пример проверки в mongo shell:
```js
use mai_ir_crawler

db.documents.countDocuments()

db.documents.find(
  { source: 'habr' },
  { url: 1, crawl_date: 1 }
).sort({ crawl_date: -1 }).limit(5)
```

## Важно
- Для корпуса обычно разумно держать `store_all_pages: false` (как сейчас), чтобы в `documents` попадали только статьи/треды, а листинги использовались только для нахождения ссылок.
