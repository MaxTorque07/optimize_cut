#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <unistd.h> // Для getcwd()

#define MAX_NUMBERS 100
int read_array [MAX_NUMBERS];
int read_numbers_from_file(const char* filename, int read_array[], int max_size);
const char* filename = "cut_input.txt"; // В Qt Creator файл обычно должен быть в папке сборки (build-*)

int found_where_put_next_leight (int order_of_the_segments []);
int summ_current_segments (int current_segments[]); //summ of remain segments
void go_to_cut (int init_leight [], int current_segments[], int *temporary_segments, int diff_segments, int temp_cut[]);
void print_order_of_the_segments (int order_of_the_segments[]);

int blank;
int cut_end;
int cut_width;
int diff_segments;
int remain;
int count_blank;
int current_max_segments;

#define TX_END "\033[33m"       //yellow
#define TX_CUT "\033[31m"       //red
#define TX_REM "\033[32m"       //green
#define TX_DEF "\033[37m"       //white
#define VT_CLR_RESET "\x1B[0m"  //reset

int main()
{
    int i, n;                         //counters
    int temp, size, change, where;    //variable

    for (i = 0; i < MAX_NUMBERS; i++)
        read_array [i] = 0;

    read_numbers_from_file(filename, read_array, MAX_NUMBERS);

    blank = read_array [0];        //length of the blank
    cut_end = read_array [1];       //leight of cut from other side of blank to aligning
    cut_width = read_array [2];     //leight of cut width with allowance

    for (i = 3; i < MAX_NUMBERS; ++i) //cause file begin from 'blank', 'cut_end', 'cut_width'
        if (read_array [i] == 0)
            break;
    diff_segments = (i - 3) / 2;              //cause file contain lines 'leight' & 'summ this leight'

    int init_leight [diff_segments];    //array of lengths of required segments
    int init_segments [diff_segments];     //array of the number of required segments
    int current_segments [diff_segments];     //the rest of the unused pieces

    n = 1;
    for (i = 0; i < diff_segments; i++)  //filling in arrays
    {
        n += 2;  //'cause leight starts in 4 line in file, piece starts in 5 line in file
        init_leight [i] = read_array [n];
        init_segments [i] = read_array [n+1];
        current_segments [i] = init_segments [i];
    }

    // validation test to cut all leight + cut width from blank - cut end*2
    for (i = 0; i < diff_segments; i++)
    {
        if (init_leight [i] + cut_width > (blank - (cut_end * 2)))
        {
            printf("Validation fail > blank is not enought to cut %dmm pieces\n", init_leight [i]);
            return (0);
        }
    }
    printf("Validation complete, blank is enought to cut all pieces\n\n");

    //sort array: init_leight, init_segments, current_segments
    size = sizeof (init_leight) / sizeof (init_leight [0]) - 1;
    change = 0;
    for (i = 0; i < size; i++)
    {
        for (n = 0; n < size; ++n)
        {
            if (init_leight [n] < init_leight [n +1])
            {
                temp = init_leight [n];
                init_leight [n] = init_leight [n+1];
                init_leight [n+1] = temp;

                temp = init_segments [n];
                init_segments [n] = init_segments [n+1];
                init_segments [n+1] = temp;

                temp = current_segments [n];
                current_segments [n] = current_segments [n+1];
                current_segments [n+1] = temp;

                change = 1;
            }
        }
        if (change == 0)
            break;
    }

    //this is maximum of number in list: if in each blank we have only 1*leight of detail + 2*cut_end + 1*cut_width + 1*remain
    current_max_segments = summ_current_segments (current_segments) * 5;

    //init order_of_the_segments [], later this array contain leight to cut (in final print)
    int order_of_the_segments [current_max_segments];
    for (i = 0; i < current_max_segments; i++)
        order_of_the_segments [i] = 0;

    //init order_of_the_segments [], later this array contain segments to cut after selection
    int temporary_segments [diff_segments];
    for (i = 0; i < diff_segments; i++)
        temporary_segments [i] = 0;

    int temp_cut [diff_segments];

    while (summ_current_segments (current_segments))
    {
        if (summ_current_segments (current_segments) == 0)
            break;
        if (summ_current_segments (current_segments) < 0)
        {
            printf("wrong cut, function summ_current_segments (current_segments) = %d", summ_current_segments (current_segments));
            return (0);
        }

        remain = blank - cut_end * 2;
        count_blank ++;

        go_to_cut (init_leight, current_segments, temporary_segments, diff_segments, temp_cut);

        where = found_where_put_next_leight(order_of_the_segments);
        order_of_the_segments [where + 2] = cut_end;

        for (i = 0; i < diff_segments; i++)
        {
            if (current_segments [i] > 0 && temporary_segments [i] > 0)
            {
                while (current_segments [i] > 0 && temporary_segments [i] > 0)
                {
                    where = found_where_put_next_leight(order_of_the_segments);
                    order_of_the_segments [where] = init_leight [i];
                    current_segments [i]--;
                    order_of_the_segments [where + 1] = cut_width;
                    order_of_the_segments [1] += cut_width;
                    remain = remain - init_leight [i] - cut_width;
                    temporary_segments [i]--;
                }
            }
        }
        where = found_where_put_next_leight(order_of_the_segments);
        order_of_the_segments [where] = remain;
        //where = found_where_put_next_leight(order_of_the_segments);
        order_of_the_segments [where+1] = cut_end;
        order_of_the_segments [0] += remain;
        order_of_the_segments [1] += cut_end * 2;
    }

    /*
    printf("order_of_the_segments\n");
    for (i = 0; i < current_max_segments; i++)
        printf ("%d ", order_of_the_segments [i]);
*/

    print_order_of_the_segments (order_of_the_segments);

    return 0;
}   //main **************************************************************************

int read_numbers_from_file(const char* filename, int read_array[], int max_size)
{
    FILE* file = fopen(filename, "r");
    if (!file)
    {
        perror("Error opening file");
        return -1;
    }

    char buffer[32];  // Достаточно для чисел до 10000
    int count = 0;

    while (count < max_size && fgets(buffer, sizeof(buffer), file))
    {
        // Удаляем символы перевода строки
        size_t len = strlen(buffer);
        while (len > 0 && (buffer[len-1] == '\n' || buffer[len-1] == '\r'))
        {
            buffer[--len] = '\0';
        }

        // Пропускаем пустые строки
        if (len == 0) continue;

        // Проверяем что строка содержит только цифры
        int valid = 1;
        for (size_t i = 0; i < len; i++)
        {
            if (!isdigit(buffer[i]))
            {
                valid = 0;
                break;
            }
        }

        if (!valid)
        {
            fprintf(stderr, "Error: Invalid number format in line: %s\n", buffer);
            fclose(file);
            return -1;
        }

        // Конвертируем строку в число с проверкой на переполнение
        int num = 0;
        for (size_t i = 0; i < len; i++)
        {
            num = num * 10 + (buffer[i] - '0');
            // Промежуточная проверка для больших чисел
            if (num > 10000) break;
        }

        // Финальная проверка диапазона
        if (num > 10000)
        {
            fprintf(stderr, "Error: Number %d exceeds maximum value (10000)\n", num);
            fclose(file);
            return -1;
        }
        read_array[count++] = num;
    }

    if (count > 0)
        printf("Read from file is OK. Successfully read %d numbers\n", count);
    else
        printf("Failed to read numbers. Check file location and permissions.\n");

    fclose(file);
    return 0;
}   //read_numbers_from_file *********************************************************

int found_where_put_next_leight (int order_of_the_segments []) //found two zeros in a row
{
    int i;
    int n = 0;
    for (i = 0; i < current_max_segments; i++)
    {
        if (order_of_the_segments [i] == 0)
        {
            n++;
            if (n == 3)
                break;
        }
        else
            n = 0;
        if (n == 3)
            break;
    }
    return (i-2);
}

int summ_current_segments (int current_segments [])
{
    int i;
    int summ = 0;
    for (i = 0; i < diff_segments; i++)
        summ += current_segments [i];
    return summ;
}   //summ_current_segments***********************************************************


void go_to_cut (int init_leight[], int current_segments[], int *temporary_segments, int diff_segments, int temp_cut [])
{
    int i;

    int min_element = remain;
    // Находим минимальный элемент массива int min_element = INT_MAX;
    for (i = 0; i < diff_segments; i++)
        if (init_leight[i] < min_element)
            min_element = init_leight[i];

    int all = 0;
    int step = 0;
    int min_rem = 0;

    while (1)
    {
        for (int i = 0; i < diff_segments; i++)
            temp_cut [i] = 0;

        for (int i = 0; i < diff_segments; i++)
            all += current_segments [i];

        // Бесконечный цикл для генерации комбинаций
        while (1)
        {
            int sum = 0;
            // Вычисляем сумму текущей комбинации
            for (int i = 0; i < diff_segments; i++)
            {
                sum += temp_cut[i] * (init_leight[i] + cut_width);
                all =- temp_cut[i];
            }

            // Проверяем условия
            if (((sum <= remain) && ((remain - sum) <= min_element)) || (all <= 0))
            {
                // Выводим комбинацию
                if (((remain - sum) <= min_rem) && (remain - sum >= 0))
                {
                    printf("Комбинация N %d: ", step);
                    for (int i = 0; i < diff_segments; i++)
                        if (temp_cut [i] > 0)
                        {
                            printf("%d*%d  ", init_leight[i], temp_cut [i]);
                            temporary_segments [i] = temp_cut [i];
                        }
                    printf("(Сумма: %d, Остаток: %d)\n", sum, remain - sum);
                    return;
                }
                step ++;
            }

            // Генерируем следующую комбинацию с учетом ограничений на использование
            int j = 0;
            while (j < diff_segments)
            {
                temp_cut [j]++;
                if ((temp_cut [j] <= current_segments[j]) && (temporary_segments [j] * (init_leight[j]  + cut_width) <= remain))
                    break;
                else
                {
                    temp_cut [j] = 0;
                    j++;
                }
            }

            // Если все комбинации перебраны, выходим из цикла
            if (j == diff_segments)
                break;
        }

        min_rem += 1;

        if (min_rem >= remain - cut_end*2)
            return;
    }
}   // ****************************************************************************


void print_order_of_the_segments (int order_of_the_segments [])
{
    int i;
    int n, step;
    n = step = 0;
    printf("\n");
    printf("blank * count_blank = %dmm * %d = %dmm\n", blank, count_blank, blank * count_blank);
    printf("remain = %dmm\n", order_of_the_segments [0]);
    printf("cuts = %dmm\n", order_of_the_segments [1]);
    printf("\n%scut_end%s, %ssegment%s, %scut_width%s, ..., %sremain%s, %scut_end%s\n\n", TX_END, VT_CLR_RESET, TX_DEF, VT_CLR_RESET, TX_CUT, VT_CLR_RESET, TX_REM, VT_CLR_RESET, TX_END, VT_CLR_RESET);

    for (i = 2; i < current_max_segments; i++)
    {
        if (order_of_the_segments [i] == 0)
        {
            n++;

            if (n == 2)
            {
                printf("\n");
                step = 0;
            }

            if (n == 3)
                break;
        }
        else
            n = 0;
        if (n == 3)
            break;

        if (order_of_the_segments [i] != 0)
        {
            step++;
            if (step == 1)
                printf("%s%4d%s, ", TX_END, order_of_the_segments [i], VT_CLR_RESET);
            else
                if ((order_of_the_segments [i+1] == 0) && (order_of_the_segments [i+2] == 0))
                    printf("%s%4d%s, ", TX_END, order_of_the_segments [i], VT_CLR_RESET);
                else
                    if ((order_of_the_segments [i+1] != 0) && (order_of_the_segments [i+2] == 0) && (order_of_the_segments [i+3] == 0))
                        printf("%s%4d%s, ", TX_REM, order_of_the_segments [i], VT_CLR_RESET);
                    else
                        if (step%2)
                            printf("%s%4d%s, ", TX_CUT, order_of_the_segments [i], VT_CLR_RESET);
                        else
                            printf("%s%4d%s, ", TX_DEF, order_of_the_segments [i], VT_CLR_RESET);
        }
    }

    printf("\n");
}
/*
int print_order_of_the_segments (int order_of_the_segments [])  //good version
{
    int i, n;
    n = 0;
    printf("\n");
    printf("blank * count_blank = %dmm * %d = %dmm\n", blank, count_blank, blank * count_blank);
    printf("remain = %dmm\n", order_of_the_segments [0]);
    printf("cuts = %dmm\n", order_of_the_segments [1]);


    for (i = 2; i < current_max_segments; i++)
    {
        if (order_of_the_segments [i] == 0)
        {
            n++;

            if (n == 2)
                printf("\n");

            if (n == 3)
                break;
        }
        else
            n = 0;
        if (n == 3)
            break;

        if (order_of_the_segments [i] != 0)
            printf("%4d, ", order_of_the_segments [i]);
    }

    printf("\n");
    return 0;
}
*/
