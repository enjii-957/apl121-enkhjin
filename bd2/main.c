/*
 * APL121 — Бие даалт №2: Оюутны дүнгийн систем (Сэдэв №9)
 * Компайл:   gcc -Wall -Wextra -std=c99 main.c -o grades
 * Ажиллуулах: ./grades   (bd2/ хавтас дотроос ажиллуулна — data/grades.txt-г ашиглана)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#ifdef _WIN32
#include <windows.h>
#endif

#define MAX_STUDENTS 50
#define NAME_LEN 60
#define LINE_LEN 256
#define FILE_NAME "data/grades.txt"

typedef struct {
    int id;
    char name[NAME_LEN];
    double score;
    int credits;
} Student;

/* Оролт дууссан (EOF, жишээ нь Ctrl+D / Ctrl+Z) эсэхийг тэмдэглэнэ */
static int inputEnded = 0;

/* Функцийн зарлалтууд (Function Prototypes) */
void setupConsole(void);
void showMenu(void);
int readLine(char *buf, int size);
int readInt(const char *prompt, int min, int max);
double readDouble(const char *prompt, double min, double max);
void readName(const char *prompt, char *dest, int destSize);
void addStudent(Student list[], int *count);
void printPadded(const char *text, int width);
const char *letterGrade(double score);
void printStudents(const Student list[], int count);
int findStudentIndexById(const Student list[], int count, int targetId);
void handleUpdateScore(Student list[], int count);
void handleSearchById(const Student list[], int count);
void handleSearchByName(const Student list[], int count);
void updateScore(Student *student, double newScore);
double recursiveWeightedSum(const Student list[], int index, int count);
void handleWeightedAverage(const Student list[], int count);
void sortByScoreDesc(Student list[], int count);
void saveToFile(const Student list[], int count, const char *filename);
int loadFromFile(Student list[], int *count, const char *filename);

int main(void) {
    Student students[MAX_STUDENTS];
    int count = 0;
    int choice;

    setupConsole();
    loadFromFile(students, &count, FILE_NAME);
    printf("'%s' файлаас %d оюутны мэдээлэл ачааллаа.\n", FILE_NAME, count);

    do {
        showMenu();
        choice = readInt("Сонголт: ", 0, 8);
        switch (choice) {
            case 1: addStudent(students, &count); break;
            case 2: printStudents(students, count); break;
            case 3: handleUpdateScore(students, count); break;
            case 4: handleSearchById(students, count); break;
            case 5: handleSearchByName(students, count); break;
            case 6: sortByScoreDesc(students, count);
                    printf("Оноогоор буурахаар эрэмбэлэгдлээ.\n");
                    printStudents(students, count); break;
            case 7: handleWeightedAverage(students, count); break;
            case 8: saveToFile(students, count, FILE_NAME); break;
            case 0: saveToFile(students, count, FILE_NAME);
                    printf("Программаас гарлаа.\n"); break;
            default: printf("0-8 хооронд сонголт хийнэ үү.\n"); break;
        }
    } while (choice != 0);

    return 0;
}

/* Windows консол дээр монгол (UTF-8) үсэг зөв харагдуулна */
void setupConsole(void) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

void showMenu(void) {
    printf("\n=== ОЮУТНЫ ДҮНГИЙН СИСТЕМ ===\n");
    printf("1. Оюутан бүртгэх\n");
    printf("2. Бүх оюутныг харах\n");
    printf("3. Оюутны оноо шинэчлэх\n");
    printf("4. ID-аар оюутан хайх\n");
    printf("5. Нэрээр оюутан хайх\n");
    printf("6. Оноогоор эрэмбэлэх (ихээс бага)\n");
    printf("7. Кредитээр жигнэсэн дундаж бодох (рекурс)\n");
    printf("8. Файл руу хадгалах\n");
    printf("0. Хадгалаад гарах\n");
}

/* ---------- Аюулгүй оролт (буруу оролтод программ унахгүй) ---------- */

/* Нэг мөр уншина. Буцаах утга: 1 = амжилттай, 2 = хэт урт, 0 = оролт дууссан */
int readLine(char *buf, int size) {
    if (fgets(buf, size, stdin) == NULL) {
        inputEnded = 1;
        return 0;
    }
    if (strchr(buf, '\n') == NULL && !feof(stdin)) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { /* илүү тэмдэгтийг хаяна */ }
        return 2;
    }
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}

/* [min, max] завсарт бүхэл тоо оруултал дахин асууна */
int readInt(const char *prompt, int min, int max) {
    char buf[LINE_LEN];
    while (1) {
        printf("%s", prompt);
        int status = readLine(buf, sizeof buf);
        if (status == 0) {
            printf("\nОролт дууслаа.\n");
            return min;
        }
        char *end;
        errno = 0;
        long value = strtol(buf, &end, 10);
        while (isspace((unsigned char)*end)) end++;
        if (status == 2 || end == buf || *end != '\0' || errno == ERANGE) {
            printf("Буруу оролт! Бүхэл тоо оруулна уу.\n");
        } else if (value < min || value > max) {
            printf("%d-%d хооронд тоо оруулна уу.\n", min, max);
        } else {
            return (int)value;
        }
    }
}

/* [min, max] завсарт бодит тоо оруултал дахин асууна */
double readDouble(const char *prompt, double min, double max) {
    char buf[LINE_LEN];
    while (1) {
        printf("%s", prompt);
        int status = readLine(buf, sizeof buf);
        if (status == 0) {
            printf("\nОролт дууслаа.\n");
            return min;
        }
        char *end;
        errno = 0;
        double value = strtod(buf, &end);
        while (isspace((unsigned char)*end)) end++;
        if (status == 2 || end == buf || *end != '\0' || errno == ERANGE || value != value) {
            printf("Буруу оролт! Тоо оруулна уу (жишээ нь 87.5).\n");
        } else if (value < min || value > max) {
            printf("%.0f-%.0f хооронд тоо оруулна уу.\n", min, max);
        } else {
            return value;
        }
    }
}

/* Нэр уншина: хоосон, хэт урт, '|' тэмдэгттэй нэрийг хүлээж авахгүй */
void readName(const char *prompt, char *dest, int destSize) {
    char buf[LINE_LEN];
    while (1) {
        printf("%s", prompt);
        int status = readLine(buf, sizeof buf);
        if (status == 0) {
            strcpy(dest, "?");
            return;
        }
        char *start = buf;
        while (isspace((unsigned char)*start)) start++;          /* урд талын зай */
        size_t len = strlen(start);
        while (len > 0 && isspace((unsigned char)start[len - 1])) {
            start[--len] = '\0';                                  /* ард талын зай */
        }
        if (status == 2 || len >= (size_t)destSize) {
            printf("Нэр хэт урт байна.\n");
        } else if (len == 0) {
            printf("Нэр хоосон байж болохгүй.\n");
        } else if (strchr(start, '|') != NULL) {
            printf("Нэрэнд '|' тэмдэгт оруулж болохгүй.\n");
        } else {
            strcpy(dest, start);
            return;
        }
    }
}

/* ---------- Үндсэн үйлдлүүд ---------- */

/* Заагч (*count) ашиглан оюутны тоог нэмэгдүүлнэ */
void addStudent(Student list[], int *count) {
    if (*count >= MAX_STUDENTS) {
        printf("Хамгийн ихдээ %d оюутан бүртгэнэ.\n", MAX_STUDENTS);
        return;
    }

    Student s;
    s.id = readInt("ID (1-99999999): ", 1, 99999999);
    if (inputEnded) return;
    if (findStudentIndexById(list, *count, s.id) != -1) {
        printf("Энэ ID аль хэдийн бүртгэгдсэн байна.\n");
        return;
    }
    readName("Оюутны нэр: ", s.name, NAME_LEN);
    s.score = readDouble("Оноо (0-100): ", 0.0, 100.0);
    s.credits = readInt("Кредит (1-10): ", 1, 10);
    if (inputEnded) return;   /* дутуу мэдээлэлтэй оюутан нэмэхгүй */

    list[*count] = s;
    (*count)++;
    printf("Оюутан амжилттай нэмэгдлээ.\n");
}

/* UTF-8 текстийг үсгийн тоогоор (байтаар биш) зэрэгцүүлж хэвлэнэ */
void printPadded(const char *text, int width) {
    int chars = 0;
    for (const char *p = text; *p != '\0'; p++) {
        if (((unsigned char)*p & 0xC0) != 0x80) chars++;  /* UTF-8 үсгийн эхний байт */
    }
    printf("%s", text);
    for (int i = chars; i < width; i++) putchar(' ');
}

/* Оноог үсгэн үнэлгээ болгоно (дүнгийн хуудсанд) */
const char *letterGrade(double score) {
    if (score >= 90.0) return "A";
    if (score >= 80.0) return "B";
    if (score >= 70.0) return "C";
    if (score >= 60.0) return "D";
    return "F";
}

void printStudents(const Student list[], int count) {
    if (count == 0) {
        printf("Бүртгэлтэй оюутан алга.\n");
        return;
    }
    printf("\n");
    printPadded("ID", 10);
    printPadded("Нэр", 24);
    printPadded("Оноо", 9);
    printPadded("Үнэлгээ", 10);
    printf("Кредит\n");
    printf("-------------------------------------------------------------\n");
    for (int i = 0; i < count; i++) {
        printf("%-10d", list[i].id);
        printPadded(list[i].name, 24);
        printf("%-9.2f%-10s%d\n", list[i].score, letterGrade(list[i].score), list[i].credits);
    }
}

/* Шугаман хайлт: олдвол индекс, олдохгүй бол -1 буцаана */
int findStudentIndexById(const Student list[], int count, int targetId) {
    for (int i = 0; i < count; i++) {
        if (list[i].id == targetId) {
            return i;
        }
    }
    return -1;
}

void handleUpdateScore(Student list[], int count) {
    int id = readInt("Оноо шинэчлэх оюутны ID: ", 1, 99999999);
    if (inputEnded) return;
    int idx = findStudentIndexById(list, count, id);
    if (idx == -1) {
        printf("Ийм ID-тай оюутан олдсонгүй.\n");
        return;
    }
    double newScore = readDouble("Шинэ оноо (0-100): ", 0.0, 100.0);
    if (inputEnded) return;
    updateScore(&list[idx], newScore);   /* struct-ийг заагчаар дамжуулж өөрчилнө */
    printf("%s-ийн оноо %.2f боллоо.\n", list[idx].name, list[idx].score);
}

void handleSearchById(const Student list[], int count) {
    int id = readInt("Хайх оюутны ID: ", 1, 99999999);
    int idx = findStudentIndexById(list, count, id);
    if (idx == -1) {
        printf("Оюутан олдсонгүй.\n");
    } else {
        printf("Олдсон: ID=%d | Нэр=%s | Оноо=%.2f (%s) | Кредит=%d\n",
               list[idx].id, list[idx].name, list[idx].score,
               letterGrade(list[idx].score), list[idx].credits);
    }
}

/* Нэрийн хэсгээр хайна (strstr): «Бат» гэвэл «Бат-Эрдэнэ», «Батбаяр» хоёулаа олдоно */
void handleSearchByName(const Student list[], int count) {
    char query[NAME_LEN];
    readName("Хайх нэр (бүтэн эсвэл хэсэг): ", query, NAME_LEN);
    int found = 0;
    for (int i = 0; i < count; i++) {
        if (strstr(list[i].name, query) != NULL) {
            printf("Олдсон: ID=%d | Нэр=%s | Оноо=%.2f | Кредит=%d\n",
                   list[i].id, list[i].name, list[i].score, list[i].credits);
            found++;
        }
    }
    if (found == 0) printf("'%s' нэртэй оюутан олдсонгүй.\n", query);
}

/* Заагч (*student) ашиглан тухайн оюутны оноог шууд өөрчилнө */
void updateScore(Student *student, double newScore) {
    if (student == NULL) return;
    if (newScore < 0.0) newScore = 0.0;
    if (newScore > 100.0) newScore = 100.0;
    student->score = newScore;
}

/* Рекурс функц: оноо * кредитийн нийлбэрийг рекурсивээр олно
 * Суурь тохиолдол: index >= count бол 0
 * Рекурсив алхам: list[index]-ийн жигнэсэн оноо + үлдсэн хэсгийн нийлбэр */
double recursiveWeightedSum(const Student list[], int index, int count) {
    if (index >= count) {
        return 0.0;
    }
    double currentWeighted = list[index].score * list[index].credits;
    return currentWeighted + recursiveWeightedSum(list, index + 1, count);
}

void handleWeightedAverage(const Student list[], int count) {
    int totalCredits = 0;
    for (int i = 0; i < count; i++) {
        totalCredits += list[i].credits;
    }
    if (count == 0 || totalCredits == 0) {
        printf("Дундаж тооцоолох оюутан эсвэл кредит алга.\n");
        return;
    }
    double average = recursiveWeightedSum(list, 0, count) / totalCredits;
    printf("Кредитээр жигнэсэн дундаж оноо: %.2f (%s), нийт кредит: %d\n",
           average, letterGrade(average), totalCredits);
}

/* Bubble sort: оноогоор буурахаар эрэмбэлнэ.
 * Оноо тэнцүү бол нэрээр нь цагаан толгойн дарааллаар (strcmp) */
void sortByScoreDesc(Student list[], int count) {
    for (int i = 0; i < count - 1; i++) {
        for (int j = 0; j < count - 1 - i; j++) {
            int lowerScore = list[j].score < list[j + 1].score;
            int sameScoreNameAfter = list[j].score == list[j + 1].score &&
                                     strcmp(list[j].name, list[j + 1].name) > 0;
            if (lowerScore || sameScoreNameAfter) {
                Student temp = list[j];
                list[j] = list[j + 1];
                list[j + 1] = temp;
            }
        }
    }
}

/* ---------- Файл ---------- */

/* Формат: эхний мөрөнд тоо, дараа нь мөр бүрт  ID|Нэр|Оноо|Кредит */
void saveToFile(const Student list[], int count, const char *filename) {
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        printf("Файл нээж чадсангүй: %s (data/ хавтас байгаа эсэхийг шалгана уу)\n", filename);
        return;
    }
    fprintf(fp, "%d\n", count);
    for (int i = 0; i < count; i++) {
        fprintf(fp, "%d|%s|%.2f|%d\n",
                list[i].id, list[i].name, list[i].score, list[i].credits);
    }
    fclose(fp);
    printf("Мэдээлэл '%s' файлд хадгалагдлаа.\n", filename);
}

/* Програм эхлэхэд файлаас уншина. Файл байхгүй бол хоосон жагсаалтаар эхэлнэ */
int loadFromFile(Student list[], int *count, const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        *count = 0;
        return 0;
    }
    int n = 0;
    if (fscanf(fp, "%d\n", &n) != 1 || n < 0 || n > MAX_STUDENTS) {
        fclose(fp);
        *count = 0;
        return 0;
    }
    for (int i = 0; i < n; i++) {
        if (fscanf(fp, "%d|%59[^|]|%lf|%d\n",
                   &list[i].id, list[i].name,
                   &list[i].score, &list[i].credits) != 4) {
            fclose(fp);
            *count = i;   /* гэмтсэн мөр хүртэлхийг үлдээнэ */
            return 1;
        }
    }
    fclose(fp);
    *count = n;
    return 1;
}
