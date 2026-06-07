#include "student.h"
#include "crypto.h"
#include <stdio.h>
#include <string.h>

void init_student_registry(StudentRegistry *registry) {
    registry->count = 0;
}

int register_student(StudentRegistry *registry, const char *student_id, 
                     const char *name, const char *public_key) {
    if (registry->count >= MAX_STUDENTS) {
        return 0;
    }
    
    // Check if already exists
    if (get_student(registry, student_id) != NULL) {
        return 0;
    }
    
    Student *s = &registry->students[registry->count];
    safe_strcpy(s->student_id, student_id, MAX_STRING_LEN);
    safe_strcpy(s->name, name, MAX_STRING_LEN);
    safe_strcpy(s->public_key, public_key, MAX_STRING_LEN);
    
    registry->count++;
    return 1;
}

Student* get_student(StudentRegistry *registry, const char *student_id) {
    for (int i = 0; i < registry->count; i++) {
        if (strcmp(registry->students[i].student_id, student_id) == 0) {
            return &registry->students[i];
        }
    }
    return NULL;
}

const char* get_student_name(StudentRegistry *registry, const char *student_id) {
    Student *s = get_student(registry, student_id);
    return s ? s->name : "Unknown";
}

int verify_student_signature(StudentRegistry *registry, const char *student_id,
                              const char *data, const char *signature) {
    (void)registry;
    return verify_mock_signature(student_id, data, signature);
}

void display_students(StudentRegistry *registry) {
    printf("\n");
    print_separator('=', 50);
    printf("REGISTERED STUDENTS\n");
    print_separator('=', 50);
    for (int i = 0; i < registry->count; i++) {
        printf("  %s: %s\n", registry->students[i].student_id, 
               registry->students[i].name);
    }
    print_separator('=', 50);
}

int student_exists(StudentRegistry *registry, const char *student_id) {
    return get_student(registry, student_id) != NULL;
}