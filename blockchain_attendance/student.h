#ifndef STUDENT_H
#define STUDENT_H

#include "utils.h"

typedef struct {
    char student_id[MAX_STRING_LEN];
    char name[MAX_STRING_LEN];
    char public_key[MAX_STRING_LEN];
} Student;

typedef struct {
    Student students[MAX_STUDENTS];
    int count;
} StudentRegistry;

// Initialize student registry
void init_student_registry(StudentRegistry *registry);

// Register a new student
int register_student(StudentRegistry *registry, const char *student_id, 
                     const char *name, const char *public_key);

// Get student by ID
Student* get_student(StudentRegistry *registry, const char *student_id);

// Get student name
const char* get_student_name(StudentRegistry *registry, const char *student_id);

// Verify signature (mock)
int verify_student_signature(StudentRegistry *registry, const char *student_id,
                              const char *data, const char *signature);

// Display all students
void display_students(StudentRegistry *registry);

// Check if student exists
int student_exists(StudentRegistry *registry, const char *student_id);

#endif