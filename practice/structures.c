#include <stdio.h>

#define STUDENT_COUNT 3

typedef struct {
    int day;
    int month;
    int year;
} Date;

typedef struct {
    char name[30];
    int age;
    Date birthDate;
} Student;

void printStudent(const Student *student);

int main(void) {
    Student students[STUDENT_COUNT] = {
        {"Alex", 20, {14, 6, 2005}},
        {"Sam", 19, {3, 11, 2006}},
        {"Jordan", 21, {27, 2, 2004}}
    };

    for (int i = 0; i < STUDENT_COUNT; i++) {
        printf("Student %d:\n", i + 1);
        printStudent(&students[i]);
        printf("\n");
    }

    return 0;
}

void printStudent(const Student *student) {
    printf("Name: %s\n", student->name);
    printf("Age: %d\n", student->age);
    printf("Birth date: %02d/%02d/%d\n",
           student->birthDate.day,
           student->birthDate.month,
           student->birthDate.year);
}