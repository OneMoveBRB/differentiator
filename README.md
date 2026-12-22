# differentiator

вычисляет обычные и частные производные.

## Building and running

CMake создаёт исполняемый файл `build/diff` и статическую библиотеку `build/src/libdifferentiator.a`. Для оптимизированной сборки используйте `-DCMAKE_BUILD_TYPE=Release`. Флаг `-DBUILD_TESTING=OFF` отключает тесты.

### Quick start

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

### Command Line Interface

```text
diff [--input FILE | --expr EXPR] [--output FILE] [--var NAME] [--latex] [--dump N]
diff --help
```

По умолчанию программа читает одно выражение из `stdin` до `EOF` и печатает результат в `stdout`. Флаги `--input` и `--expr` взаимоисключающие. Каждый параметр допускается один раз.

Значения можно передавать через `=` или пробел. У коротких флагов значение можно присоединить к букве. Например, обе команды ниже вычисляют производную по `x` и печатают её в LaTeX.

```sh
./build/diff --latex --var=x --expr='x^2*y'
./build/diff -lvx -e 'x^2*y'
```

| Параметр | Действие |
|----------------------------|---|
| `--input FILE`, `-i FILE`  | Прочитать выражение из текстового файла. Файлы (включая `stdin`) ограничены 64 КБ, нулевые байты запрещены. |
| `--expr EXPR`, `-e EXPR`   | Взять выражение для дифференцирования из аргумента `EXPR`. |
| `--output FILE`, `-o FILE` | Записать результат с переводом строки в файл. В этом режиме результат не дублируется в `stdout`. |
| `--help`, `-h`             | Показать справку и завершить работу. |
| `--var NAME`, `-v NAME`    | Взять частную производную по указанной переменной. |
| `--latex`, `-l`            | Вывести LaTeX. Без флага результат печатается в текстовом формате. |
| `--dump N`, `-d N`         | Записать [выбранные деревья](#AST-dump) в Debug режиме. Номер обязателен. |

```sh
printf '%s\n' 'x^2' | ./build/diff
# (2*x)

./build/diff --input examples/in.txt
# ((3*(x^2))+cos(x))

./build/diff --expr 'x^2*y + sin(y)' --var y --output result.txt
cat result.txt
# ((x^2)+cos(y))

./build/diff --input examples/latex.txt
# ((2*x)/((x^2)+1))

./build/diff --latex --input examples/latex.txt
# \frac{2 \cdot x}{x^{2} + 1}

./build/diff --latex --var theta -e '\sin(\theta)\cdot\alpha'
# \cos\left(\theta\right) \cdot \alpha
```

Коды выхода — `0` при успехе, `1` при ошибке чтения, обработки или записи, `2` при неверных аргументах CLI.

### Feature

Можно указать один путь для `--input` и `--output`.

## API

Публичные типы и функции объявлены в [differentiator.h](include/differentiator/differentiator.h).

### Synopsis

```c
#include <differentiator/differentiator.h>

char* DiffExpression(const char* expression, const char* variable);
char* DiffExpressionWithFormat(const char* expression, const char* variable, DiffFormat format);
char* DiffExpressionWithDump(const char* expression, const char* variable,
                             DiffFormat format, DiffDump dump);

DiffError DiffGetLastError(void);
```

### Description

`DiffExpression` возвращает производную в текстовой записи. `DiffExpressionWithFormat` позволяет выбрать формат. `DiffExpressionWithDump` в процессе дифференцирования выводит `AST` в формате `DOT` для дебага. 
На входе можно смешивать текстовую запись и команды LaTeX. Формат результата выбирается отдельно.

| Аргумент     | Назначение                              |
|--------------|-----------------------------------------|
| `expression` | Исходное выражение для дифференцирования. Пустая строка, одни пробелы и `NULL` вызывают ошибку. |
| `variable`   | Имя переменной, по которой осуществляется дифференцирование. `NULL` и `""` включают автоматический выбор. |
| `format`     | Определяет, в каком формате возвращать результат: `DIFF_FORMAT_TEXT` - текст со скобками, `DIFF_FORMAT_LATEX` - фрагмент математической формулы в `latex`. |
| `dump`       | В Debug режиме определяет, после какого этапа вывести `AST` в формате `DOT`. |

В Release допустимый номер дампа не влияет на результат и игнорируется. 

`DiffGetLastError()` возвращает код, позицию и сообщение о последнем вызове в текущем потоке.
[Таблица ошибок](#error-handling) объясняет, какие ситуации можно различить по коду.

#### Deduction of variable

При явном выборе остальные переменные считаются постоянными

| `expression`       | `variable`      | результат `DiffExpression`                    |
|--------------------|-----------------|-----------------------------------------------|
| `"x^2*y + sin(y)"` | `"x"`           | `((2*x)*y)`                                   |
| `"x^2*y + sin(y)"` | `"y"`           | `((x^2)+cos(y))`                              |
| `"x*y"`            | `"z"`           | `0`                                           |
| `"t^2"`            | `NULL` или `""` | `(2*t)`                                       |
| `"42"`             | `NULL`          | `0`                                           |
| `"x + 0*y"`        | `NULL`          | `NULL` (код ошибки `DIFF_AMBIGUOUS_VARIABLE`) |

### Return value

При успехе функции дифференцирования возвращают новую строку (ответственность за освободите через `free()` лежит на вызывающей стороне). Аргументы остаются у вызывающей стороны. 
При ошибке результат равен `NULL` (можно узнать код ошибки через `DiffGetLastError()` до следующего дифференцирования в этом потоке).

## Example

```c
#include <stdio.h>
#include <stdlib.h>

#include <differentiator/differentiator.h>

int main(void) {
    const char* expression = "\\ln\\left(x^2 + y\\right)";
    char* result = DiffExpressionWithFormat(expression, "x", DIFF_FORMAT_LATEX);

    if (result == NULL) {
        DiffError error = DiffGetLastError();

        fprintf(stderr, "%s", error.message);

        if (error.position != DIFF_NO_POSITION) {
            fprintf(stderr, " (byte %zu)", error.position);
        }

        fprintf(stderr, "\n");

        return 1;
    }

    puts(result);
    free(result);

    return 0;
}
```

## Architecture

```mermaid
flowchart LR
    A["Expression"] --> B["Lexer (LexicalAnalysis)"]
    B -->|Token array| C["Parser (SyntacticAnalysis)"]
    C -->|Original AST| D["OptimizeTree"]
    D -->|Simplified AST| E["DifferentiateTree"]
    E -->|Derivative AST| F["OptimizeTree"]
    F --> G["PrintExpressionWithFormat"]
    G --> H["Text"]
    G --> I["LaTeX"]
```

### Frontend

#### Lexical Analysis

Лексер принимает выражение и разбивает на токены. Текстовую запись и LaTeX можно смешивать, например
`sin(x) + \frac{x}{2}`. Параметр `format` управляет только печатью результата.

- Пробелы, табуляции и переводы строк разделяют токены. Лимит составляет 512 входных токенов.
- Число начинается с цифры или точки. 
  Примеры — `2`, `.5`, `1.25e-3`. Знак перед числом разбирается как унарная операция.
- Идентификатор соответствует `[A-Za-z_][A-Za-z_0-9]*`. Регистр значим.
  Для `x_{12}` имя в API — `"x_12"`, для `\theta` — `"theta"`.
- Имена текстовых функций зарезервированы. Углы задаются в радианах.

| Группа                      | Имена в текстовой записи               |
|-----------------------------|----------------------------------------|
| Корень и экспонента         | `sqrt`, `exp`                          |
| Логарифмы                   | `ln` (натуральный), `log` (десятичный) |
| Тригонометрические          | `sin`, `cos`, `tan`, `cot`             |
| Гиперболические             | `sinh`, `cosh`, `tanh`, `coth`         |
| Обратные тригонометрические | `asin`, `acos`, `atan`, `acot`         |

##### LaTeX Commands

Тело формулы передаётся без `$...$`, `\[...\]`, преамбулы и окружений. Для сложного аргумента используются скобки. Например, `\sin x^2` соответствует `sin(x^2)`, а `\sin^2 x` — `sin(x)^2`.

| Команды и обозначения | Значение | Пример входа |
|-----------------------|----------|--------------|
| `\frac`, `\dfrac`, `\tfrac` | Деление. Обе группы в фигурных скобках обязательны | `\frac{x+1}{y}` |
| `\cdot`, `\times`, `\div` | Умножение и деление | `x \cdot y \div 2` |
| `^{...}` | Возведение в степень | `x^{y+1}` |
| `\sqrt` | Квадратный корень или корень с заданным показателем | `\sqrt{x}`, `\sqrt[3]{x+1}` |
| `\exp` | Экспонента | `\exp{2x}` |
| `\ln`, `\log`, `\log_{b}` | Натуральный, десятичный логарифм и логарифм по основанию `b` | `\log_{2}{x}` |
| `\sin`, `\cos`, `\tan`, `\cot` | Синус, косинус, тангенс и котангенс | `\sin^{2}{x} + \cos^{2}{x}` |
| `\sinh`, `\cosh`, `\tanh`, `\coth` | Гиперболические функции | `\sinh{x}` |
| `\arcsin`, `\arccos`, `\arctan`, `\arccot` | Обратные тригонометрические функции | `\arctan{x}` |
| `\asin`, `\acos`, `\atan`, `\acot` | Короткие имена тех же функций на входе | `\asin{x}` |
| `\left( … \right)`, `\left[ … \right]` | Парные скобки. Открывающая и закрывающая команды должны соответствовать друг другу | `\ln\left(x^2+1\right)` |
| `\pi` | Численная константа π. Обычное `pi` — переменная | `2\pi x` |
| `_{...}` | Буквенно-цифровой индекс как часть имени | `x_{12}` соответствует `x_12` |
| `\mathrm` | Имя переменной с прямым начертанием | `\mathrm{time\_s}` соответствует `time_s` |
| `\operatorname` | Вызов известной функции по имени | `\operatorname{arccot}(x)` |
| `\,`, `\;`, `\:`, `\!`, обратная косая черта с пробелом | Управление интервалами. Лексер их пропускает | `2\,x` |

**Греческие переменные.** Для `\theta` передавайте `"theta"` в API или `--var theta` в CLI. Регистр значим. В отличие от `\pi`, команда `\Pi` задаёт переменную. Полный список из [greek.inc](src/ast/tokens/greek.inc) приведён ниже.

```text
\alpha   \beta    \gamma   \delta    \epsilon  \varepsilon
\zeta    \eta     \theta   \vartheta \iota     \kappa
\lambda  \mu      \nu      \xi       \rho      \varrho
\sigma   \varsigma \tau    \upsilon  \phi      \varphi
\chi     \psi     \omega
\Gamma   \Delta   \Theta   \Lambda   \Xi       \Pi
\Sigma   \Upsilon \Phi     \Psi      \Omega
```

Пользовательские макросы TeX не исполняются.

#### Syntactic analysis

Массив токенов преобразуется в `AST`.

##### Grammar

```ebnf
input       = sum, EOF ;
sum         = product, { ("+" | "-"), product } ;
product     = unary, { ("*" | "/" | implicit), unary } ;
unary       = ("+" | "-"), unary | power ;
power       = primary, [ "^", unary ] ;
primary     = number | variable | "\pi" | group | function, group
            | fraction | indexedRoot | baseLog | latexCall ;
group       = "(", sum, ")" | "[", sum, "]" | braces
            | "\left(", sum, "\right)" | "\left[", sum, "\right]" ;
braces      = "{", sum, "}" ;
fraction    = ("\frac" | "\dfrac" | "\tfrac"), braces, braces ;
indexedRoot = "\sqrt", "[", sum, "]", braces ;
baseLog     = "\log_", primary, argument ;
latexCall   = latexFunction, [ "^", primary ], argument ;
argument    = group | unary ;
```

### Middleend

Оптимизация `AST`

- Свёртка констант ($\sqrt(16) = 4$)
- Удаление нейтральных элементов ($x + 0 = x$)
- Упрощение операций с нулём и единицей ($x * 0 = 0$)
- Приведение подобных слагаемых ($x + x = 2x$)
- Устранение двойного отрицания ($-(-x) = x$)
- Объединение численных коэффициентов ($3 \cdot (x \cdot 2) = 6x$)
- Объединение степеней с одинаковым основанием ($a^n \cdot a^m = a^{n + m}$)
- Упрощение вложенных степеней ($(a^n)^m = a^{nm}$)
- Тригонометрические тождества ($sin(x)^2 + cos(x)^2 = 1$)

### Backend

На вход подаётся `AST`, по нему строится новое дерево по правилам дифференцирования: выполняется обход исходного `AST` от корня к листьям и для значимой вершины вызывается `DifferentiateNode`, который возвращает продифференцированное поддерево. Например:

![backend](img/backend.png)

### Error handling

`DiffGetLastError()` возвращает структуру `DiffError` по значению. Обработчик сохраняет последнюю ошибку в глобальной переменной.

| Код                       | Причина                                                             |
|---------------------------|---------------------------------------------------------------------|
| `DIFF_INVALID_INPUT`      | Входная строка отсутствует или пуста после пропуска пробелов.       |
| `DIFF_INVALID_VARIABLE`   | Недопустимое имя переменной или имя встроенной функции.             |
| `DIFF_AMBIGUOUS_VARIABLE` | Найдено несколько имён при автоматическом выборе.                   |
| `DIFF_INVALID_FORMAT`     | Передано неизвестное значение `DiffFormat`.                         |
| `DIFF_LEXICAL_ERROR`      | Лексер не распознал символ или число.                               |
| `DIFF_SYNTAX_ERROR`       | Нарушена структура выражения, например пропущена закрывающая скобка.|
| `DIFF_UNKNOWN_FUNCTION`   | Неизвестная функция или команда LaTeX.                              |
| `DIFF_TOKEN_LIMIT`        | Превышен лимит в 512 входных токенов. Он действует и при повторном разборе результата. |
| `DIFF_MEMORY_ERROR`       | Не удалось выделить память.                                         |
| `DIFF_DOMAIN_ERROR`       | Обнаружено деление на ноль или неопределённая операция, например `sqrt(-1)`. |
| `DIFF_RANGE_ERROR`        | Число или результат вычисления констант вышел за допустимый диапазон.|
| `DIFF_INVALID_DUMP`       | Неизвестное значение `DiffDump` в `DiffExpressionWithDump`.         |
| `DIFF_DUMP_ERROR`         | Не удалось записать DOT-файл. Проверьте права на текущий каталог.   |

## AST dump

CMake определяет макрос `DIFF_DEBUG` для библиотеки и подключает `src/debug/dump.c` только в конфигурации `Debug`.

Пример для Debug-сборки:

```sh
./build/diff -d 0 -e 'x^2'
dot -Tsvg original.dot -o original.svg
dot -Tsvg differentiated.dot -o differentiated.svg
dot -Tsvg optimized.dot -o optimized.svg
```

| CLI       | Значение `DiffDump`        | Файл | Момент записи |
|-----------|----------------------------|----------------------|---------------------------------|
| Без флага | `DIFF_DUMP_NONE`           | —                    | Запись отключена                |
| `-d 0`    | `DIFF_DUMP_ALL`            | Все три файла        | На каждом из трёх этапов        |
| `-d 1`    | `DIFF_DUMP_ORIGINAL`       | `original.dot`       | После синтаксического анализа, до первой оптимизации |
| `-d 2`    | `DIFF_DUMP_DIFFERENTIATED` | `differentiated.dot` | После дифференцирования, до упрощения |
| `-d 3`    | `DIFF_DUMP_OPTIMIZED`      | `optimized.dot`      | После упрощения производной, перед печатью |

### Example

#### Original

![original](img/original.svg)

#### Differentiated

![differentiated](img/differentiated.svg)


#### Optimized

![optimized](img/optimized.svg)

## GoogleTest

| Файл                                           | Что проверяет                                  |
|------------------------------------------------|------------------------------------------------|
| [test_api.cpp](tests/test_api.cpp)             | Производные, выбор переменной, ограничения и диагностику |
| [test_ast.cpp](tests/test_ast.cpp)             | Разбор, структуру дерева, ссылки на родителей и повторное упрощение |
| [test_latex.cpp](tests/test_latex.cpp)         | Команды LaTeX, расстановку скобок и повторный разбор результата |
| [test_numerical.cpp](tests/test_numerical.cpp) | Сравнение производных с центральными разностями в нескольких точках |
| [test_cli.cpp](tests/test_cli.cpp)             | Запуск CLI в отдельном процессе, параметры, файлы, потоки и дампы |
| [test_io.cpp](tests/test_io.cpp)               | Короткие чтения и записи, `EINTR` и сохранность файла при сбое |

Проверки ввода-вывода с подменой системных вызовов собираются отдельно в `io_tests`
на Linux с GCC или Clang (чтобы параметры линковщика `--wrap` действовали только на эту цель).
