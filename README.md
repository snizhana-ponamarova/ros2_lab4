# Лабораторна робота №4

## Модульне тестування C++ та вузлів ROS 2

Проєкт реалізує фільтр низьких частот і вузол моніторингу стану батареї. Для тестування використано GoogleTest, GoogleMock та rtest. Середовище виконання: ROS 2 Lyrical, C++, Docker.

### Фільтр низьких частот

Клас `LowPassFilter` виконує експоненційне згладжування масиву з коефіцієнтом 0,5. Вузол `filter_node` отримує повідомлення `Float64MultiArray` у темі `/raw_data` та публікує результат у `/filtered_data`. Порожні масиви та нечислові значення спричиняють аварійне завершення, яке перевіряється через `EXPECT_DEATH`.

### Моніторинг батареї

Вузол `battery_node` підписується на `/battery_voltage`, публікує стан аварійної зупинки в `/emergency_stop` та надає сервіс `/reset_fault` типу `Trigger`. Поріг низької напруги становить 10,5 В. Watchdog працює з частотою 1 Гц і спрацьовує після трьох викликів без нових коректних даних. Аварія фіксується до виклику сервісу за умови відновлення безпечної напруги та актуальності даних.

### Тестування

| Тест | Призначення |
|---|---|
| `test_filter` | Згладжування, перевірка коефіцієнта, аварійні тести та публікація результату вузлом |
| `test_hardware` | Перевірка викликів MockHardwareLogger з реальним ROS 2 транспортом |
| `test_battery` | Штатний режим 12,4 В, низька напруга 9,8 В, watchdog, скидання помилки при 12,0 В |

Тести rtest виконують безпосередні виклики підписок, таймерів і сервісів. Для тестових процесів задано різні ROS_DOMAIN_ID. GitHub Actions містить конфігурацію автоматичної збірки та тестування.

### Збірка та запуск тестів

```bash
colcon build --packages-select lab4_testing --cmake-args -DBUILD_TESTING=ON
source install/setup.bash
colcon test --packages-select lab4_testing --event-handlers console_direct+
colcon test-result --verbose
```

Документація: [GoogleTest](https://github.com/google/googletest), [rtest](https://github.com/Beam-and-Spyrosoft/rtest).
