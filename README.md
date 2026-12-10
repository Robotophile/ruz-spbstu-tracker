<div align="center">
  <h1>ruz-spbstu-tracker</h1>
  <p><em>Конструирование ПО 2026, Курсовой проект</em></p>
</div>

<hr />
<h2>Введение</h2>

<p><strong>Состав группы:</strong></p>
<ol>
  <li>Иванова Ксения Дмитриевна, 5140904/40105</li>
  <li>Кижин Евгений Дмитриевич, 5140904/40105</li>
  <li>Шабалин Дмитрий Данилович, 5140904/40105</li>
  <li>Щадилов Арсений, 5140904/40105</li>
</ol>

<p><strong>Тема проекта:</strong> Сервис отслеживания изменений университетского расписания (<code>API ruz.spbstu.ru</code>) с возможностью добавления групп, преподавателей и занятий в избранное и получения уведомлений об изменениях.</p>

<p><strong>Технологический стек:</strong> язык C++ (стандарт C++20), TUI-клиент, система автоматизации сборки CMake, база данных PostgreSQL, запуск посредством Docker Compose.</p>

<p><strong>Репозиторий:</strong> <a href="https://github.com/qhmsux6h4d/ruz-spbstu-tracker">github.com/qhmsux6h4d/ruz-spbstu-tracker</a></p>

<hr />
<h2>Проблема</h2>

<p>Студентам и преподавателям сложно отслеживать изменения в электронном расписании <code>ruz.spbstu.ru</code> из-за отсутствия уведомлений о правках и функции избранного, позволяющей не вводить поисковый запрос каждый раз вручную. Пользователи вынуждены регулярно проверять расписание самостоятельно, что неудобно и увеличивает вероятность пропустить важные изменения.</p>

<hr />
<h2>Требования</h2>

<p><strong>Пользовательские сценарии:</strong></p>
<ol>
  <li>Выделять важные занятия, чтобы всегда быть в курсе актуальной информации и быстро находить нужные события в расписании.</li>
  <li>Добавлять учебную группу в избранное, чтобы быстро получать её расписание.</li>
  <li>Получать уведомления, когда в расписании избранной группы происходят изменения.</li>
</ol>

<p><strong>Оценка числа пользователей:</strong> 10 000 активных пользователей в сутки (нагрузка может быть неравномерной в зависимости от времени суток и других факторов).</p>
<p><strong>Период хранения информации:</strong> 5 лет.</p>

<hr />
<h2>Архитектура</h2>

<p><strong>Диаграмма системного контекста (C4)</strong></p>
<p align="center">
  <img src="docs/c4-1-context.png" alt="Диаграмма системного контекста (C4)" width="800" />
</p>

<p><strong>Диаграмма контейнеров (C4)</strong></p>
<p align="center">
  <img src="docs/c4-2-container.png" alt="Диаграмма контейнеров (C4)" width="800" />
</p>

<p><strong>Характер нагрузки на сервис:</strong></p>
<ul>
  <li><strong>R/W:</strong> основная нагрузка приходится на чтение (просмотр сохранённых данных), запись происходит при обновлении расписания и изменении пользовательских данных — грубо <strong>90% чтения и 10% записи</strong>.</li>
  <li><strong>RPS:</strong> при 10 000 DAU и 5 запросах от пользователя получается 50 000 запросов в сутки (<strong>0.58 RPS</strong> в среднем). При пиковом коэффициенте ×15 нагрузка достигает <strong>8.7 RPS</strong>.</li>
  <li><strong>Трафик:</strong> при среднем размере запроса/ответа в 20 КБ суточный трафик между клиентом и сервером составит около <strong>1 ГБ</strong>, а на пике — <strong>174 КБ/с</strong>. Трафик между сервером и внешним API расписания зависит от числа отслеживаемых групп и частоты опроса монитора изменений.</li>
  <li><strong>Хранилище:</strong> основной объём занимают расписания, история изменений, профили пользователей, избранное и уведомления. Архитектура БД должна предусматривать масштабирование дискового пространства без изменения схемы.</li>
</ul>

<h2>Контракты API</h2>

<p>
  Взаимодействие клиента с сервером осуществляется по протоколу HTTP.
  Данные передаются в формате JSON. Все запросы и ответы с телом
  используют <code>Content-Type: application/json</code>.
</p>

<h3>Доступные endpoints</h3>

<table align="center">
  <thead>
    <tr>
      <th>Метод</th>
      <th>Endpoint</th>
      <th>Назначение</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td><code>POST</code></td>
      <td><code>/api/v1/auth/token</code></td>
      <td>Получение токена аутентификации</td>
    </tr>
    <tr>
      <td><code>GET</code></td>
      <td><code>/api/v1/groups</code></td>
      <td>Получение списка учебных групп</td>
    </tr>
    <tr>
      <td><code>GET</code></td>
      <td><code>/api/v1/teachers</code></td>
      <td>Получение списка преподавателей</td>
    </tr>
    <tr>
      <td><code>GET</code></td>
      <td><code>/api/v1/groups/{id}/schedule</code></td>
      <td>Получение расписания учебной группы</td>
    </tr>
    <tr>
      <td><code>GET</code></td>
      <td><code>/api/v1/teachers/{id}/schedule</code></td>
      <td>Получение расписания преподавателя</td>
    </tr>
    <tr>
      <td><code>GET</code></td>
      <td><code>/api/v1/favorites</code></td>
      <td>Получение списка избранного</td>
    </tr>
    <tr>
      <td><code>POST</code></td>
      <td><code>/api/v1/favorites</code></td>
      <td>Добавление объекта в избранное</td>
    </tr>
    <tr>
      <td><code>DELETE</code></td>
      <td><code>/api/v1/favorites/{id}</code></td>
      <td>Удаление объекта из избранного</td>
    </tr>
    <tr>
      <td><code>GET</code></td>
      <td><code>/api/v1/changes</code></td>
      <td>Получение обнаруженных изменений расписания</td>
    </tr>
  </tbody>
</table>

<h3>Общие параметры и форматы</h3>

<p>
  Для запросов получения расписания предусмотрен необязательный
  query-параметр <code>date</code> в формате <code>YYYY-MM-DD</code>.
  Он указывает на произвольный день интересующей недели.
  Если параметр не передан, возвращается расписание за текущую неделю.
</p>

<table align="center">
  <thead>
    <tr>
      <th>Параметр</th>
      <th>Тип</th>
      <th>Описание</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td><code>id</code></td>
      <td>integer</td>
      <td>Идентификатор группы, преподавателя или записи избранного в зависимости от endpoint.</td>
    </tr>
    <tr>
      <td><code>date</code></td>
      <td>string</td>
      <td>Дата в формате <code>YYYY-MM-DD</code>.</td>
    </tr>
  </tbody>
</table>

<h3>Коды HTTP-ответов</h3>

<table align="center">
  <thead>
    <tr>
      <th>Код</th>
      <th>Описание</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td><code>200 OK</code></td>
      <td>Запрос успешно выполнен.</td>
    </tr>
    <tr>
      <td><code>201 Created</code></td>
      <td>Ресурс успешно создан.</td>
    </tr>
    <tr>
      <td><code>204 No Content</code></td>
      <td>Запрос успешно выполнен, тело ответа отсутствует.</td>
    </tr>
    <tr>
      <td><code>400 Bad Request</code></td>
      <td>Некорректные параметры или тело запроса.</td>
    </tr>
    <tr>
      <td><code>404 Not Found</code></td>
      <td>Запрашиваемый объект не найден.</td>
    </tr>
    <tr>
      <td><code>500 Internal Server Error</code></td>
      <td>Внутренняя ошибка сервера.</td>
    </tr>
  </tbody>
</table>

<p>
  При возникновении ошибки сервер возвращает JSON-объект со следующим форматом:
</p>

<pre><code class="language-json">{
  "error": "Описание ошибки"
}</code></pre>

<h3>1. Аутентификация</h3>

<h4>POST /api/v1/auth/token</h4>

<p>Запрос токена аутентификации для указанного пользователя.</p>

<p><strong>Тело запроса:</strong></p>

<pre><code class="language-json">{
  "username": "student"
}</code></pre>

<p><strong>Параметры запроса:</strong></p>

<table align="center">
  <thead>
    <tr>
      <th>Поле</th>
      <th>Тип</th>
      <th>Описание</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td><code>username</code></td>
      <td>string</td>
      <td>Имя пользователя.</td>
    </tr>
  </tbody>
</table>

<p><strong>Успешный ответ:</strong> <code>200 OK</code> или <code>201 Created</code>.</p>

<pre><code class="language-json">{
  "token": "eyJhbGciOi..."
}</code></pre>

<p>
  <strong>Ответ с ошибкой:</strong> HTTP-код ошибки и объект
  с описанием ошибки в поле <code>error</code>.
</p>

<h3>2. Справочная информация</h3>

<h4>GET /api/v1/groups</h4>

<p>Получение списка учебных групп, сгруппированных по факультетам.</p>

<p><strong>Успешный ответ:</strong> <code>200 OK</code>.</p>

<pre><code class="language-json">[
  {
    "faculty": {
      "id": 125,
      "name": "Институт компьютерных наук и кибербезопасности",
      "abbr": "ИКНК"
    },
    "groups": [
      {
        "id": 40527,
        "name": "5132703/20101",
        "level": 3,
        "type": "common",
        "kind": 0,
        "spec": "...",
        "year": 2023
      }
    ]
  }
]</code></pre>

<p><strong>Поля:</strong></p>

<table align="center">
  <thead>
    <tr>
      <th>Поле</th>
      <th>Тип</th>
      <th>Описание</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td><code>faculty</code></td>
      <td>object</td>
      <td>Информация о факультете.</td>
    </tr>
    <tr>
      <td><code>faculty.id</code></td>
      <td>integer</td>
      <td>Идентификатор факультета.</td>
    </tr>
    <tr>
      <td><code>faculty.name</code></td>
      <td>string</td>
      <td>Полное название факультета.</td>
    </tr>
    <tr>
      <td><code>faculty.abbr</code></td>
      <td>string</td>
      <td>Сокращенное название факультета.</td>
    </tr>
    <tr>
      <td><code>groups</code></td>
      <td>array&lt;object&gt;</td>
      <td>Список учебных групп факультета.</td>
    </tr>
    <tr>
      <td><code>groups[].id</code></td>
      <td>integer</td>
      <td>Идентификатор группы.</td>
    </tr>
    <tr>
      <td><code>groups[].name</code></td>
      <td>string</td>
      <td>Название группы.</td>
    </tr>
    <tr>
      <td><code>groups[].level</code></td>
      <td>integer</td>
      <td>Курс обучения.</td>
    </tr>
    <tr>
      <td><code>groups[].type</code></td>
      <td>string</td>
      <td>Тип группы.</td>
    </tr>
    <tr>
      <td><code>groups[].kind</code></td>
      <td>integer</td>
      <td>Код вида группы.</td>
    </tr>
    <tr>
      <td><code>groups[].spec</code></td>
      <td>string</td>
      <td>Информация о специальности.</td>
    </tr>
    <tr>
      <td><code>groups[].year</code></td>
      <td>integer</td>
      <td>Год поступления.</td>
    </tr>
  </tbody>
</table>

<h4>GET /api/v1/teachers</h4>

<p>Получение списка преподавателей.</p>

<p><strong>Успешный ответ:</strong> <code>200 OK</code>.</p>

<pre><code class="language-json">{
  "teachers": [
    {
      "id": 1234,
      "oid": 5678,
      "full_name": "Иванов Иван Иванович",
      "first_name": "Иван",
      "middle_name": "Иванович",
      "last_name": "Иванов",
      "grade": "...",
      "chair": "..."
    }
  ]
}</code></pre>

<p><strong>Поля преподавателя:</strong></p>

<table align="center">
  <thead>
    <tr>
      <th>Поле</th>
      <th>Тип</th>
      <th>Описание</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td><code>id</code></td>
      <td>integer</td>
      <td>Идентификатор преподавателя.</td>
    </tr>
    <tr>
      <td><code>oid</code></td>
      <td>integer</td>
      <td>Дополнительный идентификатор преподавателя.</td>
    </tr>
    <tr>
      <td><code>full_name</code></td>
      <td>string</td>
      <td>Полное имя преподавателя.</td>
    </tr>
    <tr>
      <td><code>first_name</code></td>
      <td>string</td>
      <td>Имя.</td>
    </tr>
    <tr>
      <td><code>middle_name</code></td>
      <td>string</td>
      <td>Отчество.</td>
    </tr>
    <tr>
      <td><code>last_name</code></td>
      <td>string</td>
      <td>Фамилия.</td>
    </tr>
    <tr>
      <td><code>grade</code></td>
      <td>string</td>
      <td>Дополнительная характеристика преподавателя.</td>
    </tr>
    <tr>
      <td><code>chair</code></td>
      <td>string</td>
      <td>Название кафедры.</td>
    </tr>
  </tbody>
</table>

<h3>3. Получение расписания</h3>

<p>
  Формат ответа для обоих endpoint'ов расписания одинаков,
  за исключением объекта в корне JSON:
  <code>group</code> для расписания группы и <code>teacher</code>
  для расписания преподавателя.
</p>

<h4>GET /api/v1/groups/{id}/schedule</h4>

<p>Получение расписания указанной учебной группы.</p>

<p><strong>Параметры:</strong></p>

<table align="center">
  <thead>
    <tr>
      <th>Параметр</th>
      <th>Тип</th>
      <th>Обязательный</th>
      <th>Описание</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td><code>id</code></td>
      <td>integer</td>
      <td>Да</td>
      <td>Идентификатор учебной группы в пути запроса.</td>
    </tr>
    <tr>
      <td><code>date</code></td>
      <td>string</td>
      <td>Нет</td>
      <td>Дата, определяющая неделю расписания.</td>
    </tr>
  </tbody>
</table>

<p><strong>Пример запроса:</strong></p>

<pre><code class="language-http">GET /api/v1/groups/40527/schedule?date=2026-12-07</code></pre>

<p><strong>Успешный ответ:</strong> <code>200 OK</code>.</p>

<pre><code class="language-json">{
  "week": {
    "date_start": "2026.12.07",
    "date_end": "2026.12.13",
    "is_odd": true
  },
  "days": [
    {
      "weekday": 1,
      "date": "2026-12-07",
      "lessons": [
        {
          "subject": "Математика",
          "subject_short": "Матан",
          "type": 2,
          "typeObj": {
            "id": 2,
            "name": "Лекции",
            "abbr": "лек"
          },
          "additional_info": "",
          "time_start": "09:00",
          "time_end": "10:20",
          "parity": 0,
          "groups": [
            {
              "id": 40527,
              "name": "5132703/20101"
            }
          ],
          "teachers": [
            {
              "id": 1234,
              "full_name": "Иванов Иван Иванович"
            }
          ],
          "auditories": [
            {
              "id": 1,
              "name": "123",
              "building": {
                "id": 1,
                "name": "Главный учебный корпус"
              }
            }
          ]
        }
      ]
    }
  ],
  "group": {
    "id": 40527,
    "name": "5132703/20101"
  }
}</code></pre>

<h4>GET /api/v1/teachers/{id}/schedule</h4>

<p>Получение расписания указанного преподавателя.</p>

<p><strong>Параметры:</strong> аналогичны запросу расписания группы. Параметр <code>id</code> содержит идентификатор преподавателя.</p>

<p><strong>Успешный ответ:</strong> <code>200 OK</code>.</p>

<p>
  Структура ответа совпадает со структурой ответа
  <code>GET /api/v1/groups/{id}/schedule</code>.
  Отличия заключаются в следующем:
</p>

<ul>
  <li>В корне JSON вместо объекта <code>group</code> передается объект <code>teacher</code>.</li>
  <li>В поле <code>days[].lessons[].groups</code> перечисляются группы, для которых проводится занятие.</li>
</ul>

<h3>4. Избранное</h3>

<p>
  Для операций с избранным используется единая модель записи,
  содержащая идентификатор записи, тип объекта и сведения о самом объекте.
</p>

<h4>GET /api/v1/favorites</h4>

<p>Получение списка объектов, добавленных пользователем в избранное.</p>

<p><strong>Успешный ответ:</strong> <code>200 OK</code>.</p>

<pre><code class="language-json">{
  "favorites": [
    {
      "id": 1,
      "type": "group",
      "object": {
        "id": 40527,
        "name": "5132703/20101"
      }
    },
    {
      "id": 2,
      "type": "teacher",
      "object": {
        "id": 1234,
        "name": "Иванов Иван Иванович"
      }
    }
  ]
}</code></pre>

<h4>POST /api/v1/favorites</h4>

<p>Добавление группы или преподавателя в избранное.</p>

<p><strong>Тело запроса:</strong></p>

<pre><code class="language-json">{
  "type": "group",
  "object_id": 40527
}</code></pre>

<table align="center">
  <thead>
    <tr>
      <th>Поле</th>
      <th>Тип</th>
      <th>Описание</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td><code>type</code></td>
      <td>string</td>
      <td>Тип объекта: <code>group</code> или <code>teacher</code>.</td>
    </tr>
    <tr>
      <td><code>object_id</code></td>
      <td>integer</td>
      <td>Идентификатор добавляемой группы или преподавателя.</td>
    </tr>
  </tbody>
</table>

<p><strong>Успешный ответ:</strong> <code>201 Created</code>.</p>

<pre><code class="language-json">{
  "id": 1,
  "type": "group",
  "object": {
    "id": 40527,
    "name": "5132703/20101"
  }
}</code></pre>

<h4>DELETE /api/v1/favorites/{id}</h4>

<p>Удаление записи из избранного.</p>

<p><strong>Параметры:</strong></p>

<table align="center">
  <thead>
    <tr>
      <th>Параметр</th>
      <th>Тип</th>
      <th>Описание</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td><code>id</code></td>
      <td>integer</td>
      <td>Идентификатор записи в списке избранного.</td>
    </tr>
  </tbody>
</table>

<p><strong>Успешный ответ:</strong> <code>204 No Content</code>. Тело ответа отсутствует.</p>

<h3>5. Отслеживание изменений расписания</h3>

<h4>GET /api/v1/changes</h4>

<p>Получение списка обнаруженных изменений расписания.</p>

<p><strong>Предлагаемый формат успешного ответа:</strong> <code>200 OK</code>.</p>

<pre><code class="language-json">{
  "changes": [
    {
      "id": 1,
      "entity": {
        "type": "group",
        "id": 40527,
        "name": "5132703/20101"
      },
      "detected_at": "2026-12-10T12:30:00Z",
      "lesson_date": "2026-12-07",
      "subject": "Математика",
      "change_type": "updated",
      "description": "Изменилось время проведения занятия",
      "before": {
        "time_start": "09:00",
        "time_end": "10:20"
      },
      "after": {
        "time_start": "10:30",
        "time_end": "11:50"
      }
    }
  ]
}</code></pre>

<table align="center">
  <thead>
    <tr>
      <th>Поле</th>
      <th>Тип</th>
      <th>Описание</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td><code>id</code></td>
      <td>integer</td>
      <td>Идентификатор обнаруженного изменения.</td>
    </tr>
    <tr>
      <td><code>entity</code></td>
      <td>object</td>
      <td>Группа или преподаватель, расписание которого изменилось.</td>
    </tr>
    <tr>
      <td><code>detected_at</code></td>
      <td>string</td>
      <td>Дата и время обнаружения изменения в формате ISO 8601.</td>
    </tr>
    <tr>
      <td><code>lesson_date</code></td>
      <td>string</td>
      <td>Дата занятия.</td>
    </tr>
    <tr>
      <td><code>subject</code></td>
      <td>string</td>
      <td>Название учебного предмета.</td>
    </tr>
    <tr>
      <td><code>change_type</code></td>
      <td>string</td>
      <td>Тип изменения: <code>added</code>, <code>updated</code> или <code>removed</code>.</td>
    </tr>
    <tr>
      <td><code>description</code></td>
      <td>string</td>
      <td>Текстовое описание изменения.</td>
    </tr>
    <tr>
      <td><code>before</code></td>
      <td>object / null</td>
      <td>Состояние занятия до изменения.</td>
    </tr>
    <tr>
      <td><code>after</code></td>
      <td>object / null</td>
      <td>Состояние занятия после изменения.</td>
    </tr>
  </tbody>
</table>


<p><strong>Нефункциональные требования:</strong></p>

<div align="center">
<table>
  <thead>
    <tr>
      <th>Операция</th>
      <th>Ожидаемое время отклика</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td>Получение расписания из БД</td>
      <td>до 300 мс</td>
    </tr>
    <tr>
      <td>Получение списка избранного</td>
      <td>до 300 мс</td>
    </tr>
    <tr>
      <td>Получение истории изменений</td>
      <td>до 300 мс</td>
    </tr>
    <tr>
      <td>Добавление или удаление избранного</td>
      <td>до 300 мс</td>
    </tr>
    <tr>
      <td>Первичное получение расписания из внешнего API</td>
      <td>до 3 секунд</td>
    </tr>
  </tbody>
</table>
</div>

<p><strong>Структура базы данных:</strong></p>

<div align="center">
<table>
  <thead>
    <tr>
      <th>Таблица</th>
      <th>Описание</th>
      <th>Поля</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td><code>users</code></td>
      <td>Пользователи сервиса</td>
      <td><code>id</code> (PK), <code>username</code>, <code>created_at</code></td>
    </tr>
    <tr>
      <td><code>groups</code></td>
      <td>Учебные группы</td>
      <td><code>id</code> (PK), <code>name</code></td>
    </tr>
    <tr>
      <td><code>teachers</code></td>
      <td>Преподаватели</td>
      <td><code>id</code> (PK), <code>name</code></td>
    </tr>
    <tr>
      <td><code>favorites</code></td>
      <td>Избранные объекты пользователей</td>
      <td><code>id</code> (PK), <code>user_id</code> (FK), <code>group_id</code> (FK, nullable), <code>teacher_id</code> (FK, nullable), <code>created_at</code></td>
    </tr>
    <tr>
      <td><code>lessons</code></td>
      <td>Актуальные занятия в расписании</td>
      <td><code>id</code> (PK), <code>group_id</code> (FK), <code>teacher_id</code> (FK), <code>name</code>, <code>start_time</code>, <code>end_time</code>, <code>location</code></td>
    </tr>
    <tr>
      <td><code>changes</code></td>
      <td>История обнаруженных изменений</td>
      <td><code>id</code> (PK), <code>lesson_id</code> (FK), <code>change_type</code>, <code>old_data</code>, <code>new_data</code>, <code>detected_at</code></td>
    </tr>
    <tr>
      <td><code>notifications</code></td>
      <td>Уведомления для пользователей</td>
      <td><code>id</code> (PK), <code>user_id</code> (FK), <code>change_id</code> (FK), <code>created_at</code>, <code>is_read</code></td>
    </tr>
  </tbody>
</table>
</div>

<p>Схема БД и обоснование соответствия нефункциональным требованиям</p>
<p>Схема масштабирования сервиса при росте нагрузки в 10 раз</]>
