/* university_registration.c
   University Course Registration System (C) - Final
   - Departments: ICT, M&C, EVD (existing behavior preserved)
   - Smart timeslot parsing & clash detection
   - Publish-based grade workflow
   - Full letter-grade support (A, B+, B, C, D, F) with points mapping:
       A = 10, B+ = 9, B = 8, C = 7, D = 6, F = 0
   - grades.txt format:
       student_id|course_code|letter|points|marks|published
     where marks = -1 if not provided, published = 0 (draft) or 1 (published)
   - GPA calculation (based on published grades only)
   - Earned credits updated when grades are published (credits for non-F grades)
   - All previous menus and features retained
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_LINE 512
#define MAX_ID 32
#define MAX_NAME 100
#define MAX_DEPT 20
#define MAX_CODE 16
#define MAX_TIME 64
#define MAX_COURSES 1000
#define MAX_STUDENTS 1000
#define MAX_REGS 5000
#define MAX_GRADES 5000
#define CREDIT_LIMIT 24
#define PASS_LETTER_THRESHOLD 'P' /* not used directly */

/* Structures */

typedef struct {
    char id[MAX_ID];
    char name[MAX_NAME];
    char password[64];
    int year;
    int semester;
    char dept[MAX_DEPT];
    int earned_credits;
} Student;

typedef struct {
    char code[MAX_CODE];
    char name[MAX_NAME];
    char dept[MAX_DEPT];
    int credits;
    int capacity;
    int enrolled;
    char timeslot[MAX_TIME];
    char instructor[MAX_NAME];
} Course;

typedef struct {
    char student_id[MAX_ID];
    char course_code[MAX_CODE];
} Registration;

typedef struct {
    char student_id[MAX_ID];
    char course_code[MAX_CODE];
    char letter[4]; /* "A", "B+", ... or "-" */
    int points;     /* numeric points: A=10, B+=9, ... F=0 */
    int marks;      /* optional numeric marks, -1 if not present */
    int published;  /* 0 = draft, 1 = published */
} Grade;

/* Parsed timeslot */
typedef struct {
    int day; /* 0=Mon..6=Sun, -1 invalid */
    int start_minutes;
    int end_minutes;
} TSParsed;

/* Globals */
Student students[MAX_STUDENTS];
int student_count = 0;

Course courses[MAX_COURSES];
int course_count = 0;

Registration regs[MAX_REGS];
int reg_count = 0;

Grade grades[MAX_GRADES];
int grade_count = 0;

/* ---------- Helper funcs ---------- */

static void trim_newline(char *s) {
    if (!s) return;
    size_t n = strlen(s);
    while (n>0 && (s[n-1]=='\n' || s[n-1]=='\r')) { s[n-1] = '\0'; --n; }
}

/* ---------- File I/O ---------- */

void load_admin_if_missing();//3
void load_students();//1
void save_students();//1
void load_courses();//1
void save_courses();//1
void load_regs();//2
void save_regs();//2
void load_grades();//1
void save_grades();//1

void load_admin_if_missing() {
    FILE *f = fopen("admin.txt", "r");
    if (!f) {
        f = fopen("admin.txt", "w");
        if (!f) { printf("Error creating admin file.\n"); return; }
        fprintf(f, "admin|admin123\n");
        fclose(f);
        return;
    }
    fclose(f);
}

void load_students() {
    student_count = 0;
    FILE *f = fopen("students.txt", "r");
    if (!f) return;
    char line[MAX_LINE];
    while (fgets(line, sizeof(line), f)) {
        trim_newline(line);
        if (strlen(line)==0) continue;
        Student s;
        char tmp[MAX_LINE];
        strncpy(tmp, line, MAX_LINE); tmp[MAX_LINE-1]=0;
        char *tok = strtok(tmp, "|");
        if (!tok) continue;
        strncpy(s.id, tok, MAX_ID); s.id[MAX_ID-1]=0;
        tok = strtok(NULL, "|"); strncpy(s.name, tok?tok:"", MAX_NAME);
        tok = strtok(NULL, "|"); strncpy(s.password, tok?tok:"", 64);
        tok = strtok(NULL, "|"); s.year = tok?atoi(tok):1;
        tok = strtok(NULL, "|"); s.semester = tok?atoi(tok):1;
        tok = strtok(NULL, "|"); strncpy(s.dept, tok?tok:"", MAX_DEPT);
        tok = strtok(NULL, "|"); s.earned_credits = tok?atoi(tok):0;
        students[student_count++] = s;
        if (student_count>=MAX_STUDENTS) break;
    }
    fclose(f);
}

void save_students() {
    FILE *f = fopen("students.txt", "w");
    if (!f) { printf("Error saving students.\n"); return; }
    for (int i=0;i<student_count;i++) {
        Student *s = &students[i];
        fprintf(f, "%s|%s|%s|%d|%d|%s|%d\n",
                s->id, s->name, s->password, s->year, s->semester, s->dept, s->earned_credits);
    }
    fclose(f);
}

void load_courses() {
    course_count = 0;
    FILE *f = fopen("courses.txt", "r");
    if (!f) return;
    char line[MAX_LINE];
    while (fgets(line, sizeof(line), f)) {
        trim_newline(line);
        if (strlen(line)==0) continue;
        Course c;
        char tmp[MAX_LINE];
        strncpy(tmp, line, MAX_LINE); tmp[MAX_LINE-1]=0;
        char *tok = strtok(tmp, "|");
        if (!tok) continue;
        strncpy(c.code, tok, MAX_CODE); c.code[MAX_CODE-1]=0;
        tok = strtok(NULL, "|"); strncpy(c.name, tok?tok:"", MAX_NAME);
        tok = strtok(NULL, "|"); strncpy(c.dept, tok?tok:"", MAX_DEPT);
        tok = strtok(NULL, "|"); c.credits = tok?atoi(tok):0;
        tok = strtok(NULL, "|"); c.capacity = tok?atoi(tok):0;
        tok = strtok(NULL, "|"); c.enrolled = tok?atoi(tok):0;
        tok = strtok(NULL, "|"); strncpy(c.timeslot, tok?tok:"", MAX_TIME);
        tok = strtok(NULL, "|");
        if (tok) strncpy(c.instructor, tok, MAX_NAME); else c.instructor[0]=0;
        courses[course_count++] = c;
        if (course_count>=MAX_COURSES) break;
    }
    fclose(f);
}

void save_courses() {
    FILE *f = fopen("courses.txt", "w");
    if (!f) { printf("Error saving courses.\n"); return; }
    for (int i=0;i<course_count;i++) {
        Course *c = &courses[i];
        fprintf(f, "%s|%s|%s|%d|%d|%d|%s|%s\n",
                c->code, c->name, c->dept, c->credits, c->capacity, c->enrolled, c->timeslot, c->instructor[0]?c->instructor:"");
    }
    fclose(f);
}

void load_regs() {
    reg_count = 0;
    FILE *f = fopen("registrations.txt", "r");
    if (!f) return;
    char line[MAX_LINE];
    while (fgets(line, sizeof(line), f)) {
        trim_newline(line);
        if (strlen(line)==0) continue;
        Registration r;
        char tmp[MAX_LINE];
        strncpy(tmp, line, MAX_LINE); tmp[MAX_LINE-1]=0;
        char *tok = strtok(tmp, "|");
        if (!tok) continue;
        strncpy(r.student_id, tok, MAX_ID); r.student_id[MAX_ID-1]=0;
        tok = strtok(NULL, "|"); strncpy(r.course_code, tok?tok:"", MAX_CODE);
        regs[reg_count++] = r;
        if (reg_count>=MAX_REGS) break;
    }
    fclose(f);
}

void save_regs() {
    FILE *f = fopen("registrations.txt", "w");
    if (!f) { printf("Error saving registrations.\n"); return; }
    for (int i=0;i<reg_count;i++) {
        fprintf(f, "%s|%s\n", regs[i].student_id, regs[i].course_code);
    }
    fclose(f);
}

/* grades: student_id|course_code|letter|points|marks|published */
void load_grades() {
    grade_count = 0;
    FILE *f = fopen("grades.txt", "r");
    if (!f) return;
    char line[MAX_LINE];
    while (fgets(line, sizeof(line), f)) {
        trim_newline(line);
        if (strlen(line)==0) continue;
        Grade g;
        char tmp[MAX_LINE];
        strncpy(tmp, line, MAX_LINE); tmp[MAX_LINE-1]=0;
        char *tok = strtok(tmp, "|");
        if (!tok) continue;
        strncpy(g.student_id, tok, MAX_ID); g.student_id[MAX_ID-1]=0;
        tok = strtok(NULL, "|"); strncpy(g.course_code, tok?tok:"", MAX_CODE);
        tok = strtok(NULL, "|"); strncpy(g.letter, tok?tok:"-", 3); g.letter[3]=0;
        tok = strtok(NULL, "|"); g.points = tok?atoi(tok):0;
        tok = strtok(NULL, "|"); g.marks = tok?atoi(tok):-1;
        tok = strtok(NULL, "|"); g.published = tok?atoi(tok):0;
        grades[grade_count++] = g;
        if (grade_count>=MAX_GRADES) break;
    }
    fclose(f);
}

void save_grades() {
    FILE *f = fopen("grades.txt", "w");
    if (!f) { printf("Error saving grades.\n"); return; }
    for (int i=0;i<grade_count;i++) {
        Grade *g = &grades[i];
        fprintf(f, "%s|%s|%s|%d|%d|%d\n", g->student_id, g->course_code, g->letter, g->points, g->marks, g->published);
    }
    fclose(f);
}

/* ---------- Utility ---------- */

int find_student_index(const char *id) {
    for (int i=0;i<student_count;i++) if(strcmp(students[i].id, id)==0) return i;
    return -1;
}

int find_course_index(const char *code) {
    for (int i=0;i<course_count;i++) if (strcmp(courses[i].code, code)==0) return i;
    return -1;
}

int is_registered(const char *student_id, const char *course_code) {
    for (int i=0;i<reg_count;i++)
        if (strcmp(regs[i].student_id, student_id)==0 && strcmp(regs[i].course_code, course_code)==0)
            return 1;
    return 0;
}

int student_total_registered_credits(const char *student_id) {
    int sum = 0;
    for (int i=0;i<reg_count;i++) {
        if (strcmp(regs[i].student_id, student_id)==0) {
            int idx = find_course_index(regs[i].course_code);
            if (idx>=0) sum += courses[idx].credits;
        }
    }
    return sum;
}

void add_registration(const char *student_id, const char *course_code) {
    if (reg_count >= MAX_REGS) { printf("Registration storage full.\n"); return; }
    Registration r;
    strncpy(r.student_id, student_id, MAX_ID); r.student_id[MAX_ID-1]=0;
    strncpy(r.course_code, course_code, MAX_CODE); r.course_code[MAX_CODE-1]=0;
    regs[reg_count++] = r;
    save_regs();
}

void remove_registration(const char *student_id, const char *course_code) {
    int found = -1;
    for (int i=0;i<reg_count;i++) {
        if (strcmp(regs[i].student_id, student_id)==0 && strcmp(regs[i].course_code, course_code)==0) {
            found = i; break;
        }
    }
    if (found>=0) {
        for (int i=found;i<reg_count-1;i++) regs[i] = regs[i+1];
        reg_count--;
        save_regs();
    }
}

void pause_console() {
    printf("\nPress Enter to continue...");
    while (getchar()!='\n');
}

/* ---------- UI helpers (kept simple per request) ---------- */

void print_box(const char *title) {
    int len = (int)strlen(title) + 4;
    for (int i=0;i<len;i++) putchar('*');
    printf("\n* %s *\n", title);
    for (int i=0;i<len;i++) putchar('*');
    printf("\n");
}

void print_courses_table() {
    printf("\n-------------------------------------------------------------------------------------------------\n");
    printf("| %-8s | %-30s | %-6s | %-7s | %-8s | %-12s | %-12s |\n", "Code", "Name", "Dept", "Credits", "SeatsLeft", "Timeslot", "Instructor");
    printf("-------------------------------------------------------------------------------------------------\n");
    for (int i=0;i<course_count;i++){
        Course *c = &courses[i];
        printf("| %-8s | %-30s | %-6s | %-7d | %-8d | %-12s | %-12s |\n",
               c->code, c->name, c->dept, c->credits, c->capacity - c->enrolled, c->timeslot, c->instructor[0]?c->instructor:"-");
    }
    printf("-------------------------------------------------------------------------------------------------\n");
}

void print_courses_table_filtered_by_dept(const char *dept) {
    printf("\n-------------------------------------------------------------------------------------------------\n");
    printf("| %-8s | %-30s | %-6s | %-7s | %-8s | %-12s | %-12s |\n", "Code", "Name", "Dept", "Credits", "SeatsLeft", "Timeslot", "Instructor");
    printf("-------------------------------------------------------------------------------------------------\n");
    for (int i=0;i<course_count;i++) {
        Course *c = &courses[i];
        if (strcmp(c->dept, "ALL")==0 || strcmp(c->dept, dept)==0) {
            printf("| %-8s | %-30s | %-6s | %-7d | %-8d | %-12s | %-12s |\n",
                   c->code, c->name, c->dept, c->credits, c->capacity - c->enrolled, c->timeslot, c->instructor[0]?c->instructor:"-");
        }
    }
    printf("-------------------------------------------------------------------------------------------------\n");
}

/* ---------- Timeslot parsing & overlap ---------- */

int day_str_to_index(const char *d) {
    if (!d) return -1;
    char s[16]; strncpy(s, d, 15); s[15]=0;
    for (int i=0;i<(int)strlen(s);i++) s[i] = (char)tolower(s[i]);
    if (strncmp(s, "mon", 3)==0) return 0;
    if (strncmp(s, "tue", 3)==0) return 1;
    if (strncmp(s, "wed", 3)==0) return 2;
    if (strncmp(s, "thu", 3)==0) return 3;
    if (strncmp(s, "fri", 3)==0) return 4;
    if (strncmp(s, "sat", 3)==0) return 5;
    if (strncmp(s, "sun", 3)==0) return 6;
    return -1;
}

/* parse times like "Mon 9-11" or "Tue 09:00-11:30" */
TSParsed parse_timeslot(const char *s) {
    TSParsed out; out.day = -1; out.start_minutes = out.end_minutes = 0;
    if (!s || strlen(s)==0) return out;
    char tmp[MAX_TIME]; strncpy(tmp, s, MAX_TIME); tmp[MAX_TIME-1]=0;
    trim_newline(tmp);
    char *p = tmp;
    while (*p && isspace((unsigned char)*p)) p++;
    char daytok[16] = {0}; int i=0;
    while (*p && !isspace((unsigned char)*p) && i<15) daytok[i++] = *p++;
    daytok[i]=0;
    int day = day_str_to_index(daytok);
    if (day<0) return out;
    while (*p && isspace((unsigned char)*p)) p++;
    if (!*p) return out;
    char timerange[64]; strncpy(timerange, p, 63); timerange[63]=0;
    char *dash = strchr(timerange, '-');
    if (!dash) return out;
    *dash = '\0';
    char *start = timerange;
    char *end = dash + 1;
    trim_newline(start); trim_newline(end);
    /* parse time to minutes */
    int parse_time_to_minutes(const char *t) {
        if (!t) return -1;
        int h=0,m=0;
        const char *c = strchr(t, ':');
        if (c) {
            char hh[8]={0}, mm[8]={0};
            int lenh = (int)(c - t);
            if (lenh >= (int)sizeof(hh)) lenh = (int)sizeof(hh)-1;
            strncpy(hh, t, lenh); hh[lenh]=0;
            strncpy(mm, c+1, 7); mm[7]=0;
            h = atoi(hh); m = atoi(mm);
        } else {
            h = atoi(t); m = 0;
        }
        if (h<0) h=0; if (m<0) m=0;
        return h*60 + m;
    }
    int sm = parse_time_to_minutes(start);
    int em = parse_time_to_minutes(end);
    if (sm < 0 || em <= 0 || em <= sm) { out.day = -1; return out; }
    out.day = day; out.start_minutes = sm; out.end_minutes = em;
    return out;
}

int timeslot_overlap(const char *a, const char *b) {
    if (!a || !b) return 0;
    TSParsed A = parse_timeslot(a);
    TSParsed B = parse_timeslot(b);
    if (A.day == -1 || B.day == -1) {
        if (strlen(a)>0 && strcmp(a,b)==0) return 1;
        return 0;
    }
    if (A.day != B.day) return 0;
    if (A.start_minutes < B.end_minutes && B.start_minutes < A.end_minutes) return 1;
    return 0;
}

/* ---------- Grade helpers (mapping) ---------- */
//                                                  1
/* letter must be "A", "B+", "B", "C", "D", "F" */
int letter_to_points(const char *letter) {
    if (!letter || strlen(letter)==0) return 0;
    if (strcmp(letter, "A")==0) return 10;
    if (strcmp(letter, "B+")==0) return 9;
    if (strcmp(letter, "B")==0) return 8;
    if (strcmp(letter, "C")==0) return 7;
    if (strcmp(letter, "D")==0) return 6;
    if (strcmp(letter, "F")==0) return 0;
    return 0;
}

int find_grade_index(const char *student_id, const char *course_code) {
    for (int i=0;i<grade_count;i++) {
        if (strcmp(grades[i].student_id, student_id)==0 && strcmp(grades[i].course_code, course_code)==0)
            return i;
    }
    return -1;
}

/* ---------- Menus & core features ---------- */

void main_menu();
int admin_login();//3
void admin_menu();//3

/* admin features */
void admin_add_course();//3
void admin_modify_course();
void admin_remove_course();
void admin_view_courses();
void admin_view_students();
void admin_add_student();
void admin_modify_student();
void admin_remove_student();
void admin_search_student();//4
void admin_sort_students_by_name();//4
void admin_sort_students_by_id();//4
void admin_view_course_enrollments();//3

/* grade features */
void admin_assign_grade();    /* create or update draft grade (letter) */
void admin_publish_grades();  /* publish all draft grades (apply credits & update student earned_credits) */
void admin_generate_student_report();                   //1
void admin_export_student_report_txt();
void admin_export_course_report_txt();

/* student features */
void student_menu(const char *student_id);//1
void student_view_profile(const char *student_id);//1
void student_update_profile(const char *student_id);//1
void student_view_available_courses(const char *student_id);//2
void student_register_course(const char *student_id);//2
void student_deregister_course(const char *student_id);//2
void student_view_timetable(const char *student_id);//4
void student_view_gradecard_and_gpa(const char *student_id);//1

/* Implementations */

int main() {
    load_admin_if_missing();
    load_students();
    load_courses();
    load_regs();
    load_grades();
    main_menu();
    return 0;
}

void main_menu() {
    while (1) {
        system("clear||cls");
        print_box("UNIVERSITY COURSE REGISTRATION - MAIN MENU");
        printf("1. Student Login\n");
        printf("2. Student Signup (create account)\n");
        printf("3. Admin Login\n");
        printf("4. Exit\n");
        printf("Select option: ");
        int opt = 0;
        if (scanf("%d", &opt)!=1) { while (getchar()!='\n'); continue; }
        while (getchar()!='\n');
        if (opt==1) {
            char sid[MAX_ID], pwd[64];
            printf("Enter Student ID: "); fgets(sid, MAX_ID, stdin); trim_newline(sid);
            printf("Enter Password: "); fgets(pwd, 64, stdin); trim_newline(pwd);
            int idx = find_student_index(sid);
            if (idx<0) {
                printf("No such student. Signup first.\n"); pause_console(); continue;
            }
            if (strcmp(students[idx].password, pwd)!=0) {
                printf("Incorrect password.\n"); pause_console(); continue;
            }
            student_menu(sid);
        } else if (opt==2) {
            admin_add_student(); /* reuse admin function */
        } else if (opt==3) {
            if (admin_login()) admin_menu();
            else { printf("Admin login failed.\n"); pause_console(); }
        } else if (opt==4) {
            save_students(); save_courses(); save_regs(); save_grades();
            printf("Exiting. Data saved.\n");
            break;
        } else {
            printf("Invalid option.\n"); pause_console();
        }
    }
}

/* ---------- Admin ---------- */

int admin_login() {
    char uname[64], pwd[64];
    printf("Admin Username: "); fgets(uname, 64, stdin); trim_newline(uname);
    printf("Admin Password: "); fgets(pwd, 64, stdin); trim_newline(pwd);
    FILE *f = fopen("admin.txt", "r");
    if (!f) { printf("Admin file missing.\n"); return 0; }
    char line[MAX_LINE];
    if (!fgets(line, sizeof(line), f)) { fclose(f); return 0; }
    fclose(f);
    trim_newline(line);
    char *a = strtok(line, "|");
    char *b = strtok(NULL, "|");
    if (!a || !b) return 0;
    return (strcmp(a, uname)==0 && strcmp(b, pwd)==0);
}

void admin_menu() {
    while (1) {
        system("clear||cls");
        print_box("ADMIN MENU");
        printf("1. Add Course\n");
        printf("2. Modify Course\n");
        printf("3. Remove Course\n");
        printf("4. View Courses\n");
        printf("5. View Students\n");
        printf("6. Add Student\n");
        printf("7. Modify Student\n");
        printf("8. Remove Student\n");
        printf("9. Search Student\n");
        printf("10. Sort Students by Name\n");
        printf("11. Sort Students by ID\n");
        printf("12. View Course Enrollments\n");
        printf("13. Assign/Update Grade (draft)\n");
        printf("14. Publish Grades (apply credits)\n");
        printf("15. Generate Student Report (console)\n");
        printf("16. Export Student Report to TXT\n");
        printf("17. Export Course Report to TXT\n");
        printf("18. Back to Main Menu\n");
        printf("Choose option: ");
        int opt = 0;
        if (scanf("%d",&opt)!=1) { while(getchar()!='\n'); continue; }
        while (getchar()!='\n');
        if (opt==1) admin_add_course();
        else if (opt==2) admin_modify_course();
        else if (opt==3) admin_remove_course();
        else if (opt==4) admin_view_courses();
        else if (opt==5) admin_view_students();
        else if (opt==6) admin_add_student();
        else if (opt==7) admin_modify_student();
        else if (opt==8) admin_remove_student();
        else if (opt==9) admin_search_student();
        else if (opt==10) admin_sort_students_by_name();
        else if (opt==11) admin_sort_students_by_id();
        else if (opt==12) admin_view_course_enrollments();
        else if (opt==13) admin_assign_grade();
        else if (opt==14) admin_publish_grades();
        else if (opt==15) admin_generate_student_report();
        else if (opt==16) admin_export_student_report_txt();
        else if (opt==17) admin_export_course_report_txt();
        else if (opt==18) { save_students(); save_courses(); save_regs(); save_grades(); break; }
        else { printf("Invalid.\n"); pause_console(); }
    }
}

/* Course functions (unchanged) */

void admin_add_course() {
    Course c;
    char temp[MAX_LINE];
    printf("Enter course code (e.g., ICT101): "); fgets(temp, MAX_CODE, stdin); trim_newline(temp); strncpy(c.code,temp,MAX_CODE); c.code[MAX_CODE-1]=0;
    if (find_course_index(c.code)>=0) { printf("Course already exists.\n"); pause_console(); return; }
    printf("Enter course name: "); fgets(c.name, MAX_NAME, stdin); trim_newline(c.name);
    printf("Enter department (e.g., ICT, M&C, EVD): "); fgets(c.dept, MAX_DEPT, stdin); trim_newline(c.dept);
    printf("Enter credits: "); scanf("%d",&c.credits); while(getchar()!='\n');
    printf("Enter capacity (max seats): "); scanf("%d",&c.capacity); while(getchar()!='\n');
    c.enrolled = 0;
    printf("Enter timeslot (e.g., Mon 09:00-10:30): "); fgets(c.timeslot, MAX_TIME, stdin); trim_newline(c.timeslot);
    printf("Enter instructor name (optional): "); fgets(c.instructor, MAX_NAME, stdin); trim_newline(c.instructor);
    courses[course_count++] = c;
    save_courses();
    printf("Course added.\n"); pause_console();
}

void admin_modify_course() {
    char code[MAX_CODE];
    printf("Enter course code to modify: "); fgets(code, MAX_CODE, stdin); trim_newline(code);
    int idx = find_course_index(code);
    if (idx<0) { printf("Course not found.\n"); pause_console(); return; }
    Course *c = &courses[idx];
    printf("Modifying %s - %s\n", c->code, c->name);
    printf("Enter new name (blank to keep): "); char tmp[MAX_LINE]; fgets(tmp, MAX_LINE, stdin); trim_newline(tmp);
    if (strlen(tmp)) strncpy(c->name, tmp, MAX_NAME);
    printf("Enter new dept (blank to keep): "); fgets(tmp, MAX_LINE, stdin); trim_newline(tmp); if (strlen(tmp)) strncpy(c->dept, tmp, MAX_DEPT);
    printf("Enter credits (-1 to keep): "); int v; if (scanf("%d",&v)==1){ if (v>=0) c->credits=v; } while(getchar()!='\n');
    printf("Enter capacity (-1 to keep): "); if (scanf("%d",&v)==1){ if (v>=0) c->capacity = v; } while(getchar()!='\n');
    printf("Enter timeslot (blank to keep): "); fgets(tmp, MAX_LINE, stdin); trim_newline(tmp); if (strlen(tmp)) strncpy(c->timeslot, tmp, MAX_TIME);
    printf("Enter instructor (blank to keep): "); fgets(tmp, MAX_LINE, stdin); trim_newline(tmp); if (strlen(tmp)) strncpy(c->instructor, tmp, MAX_NAME);
    if (c->enrolled > c->capacity) c->enrolled = c->capacity;
    save_courses();
    printf("Course updated.\n"); pause_console();
}

void admin_remove_course() {
    char code[MAX_CODE];
    printf("Enter course code to remove: "); fgets(code, MAX_CODE, stdin); trim_newline(code);
    int idx = find_course_index(code);
    if (idx<0) { printf("Course not found.\n"); pause_console(); return; }
    /* remove registrations */
    for (int i=0;i<reg_count;i++) {
        if (strcmp(regs[i].course_code, code)==0) {
            for (int j=i;j<reg_count-1;j++) regs[j]=regs[j+1];
            reg_count--; i--;
        }
    }
    /* remove grades for course */
    for (int i=0;i<grade_count;i++) {
        if (strcmp(grades[i].course_code, code)==0) {
            for (int j=i;j<grade_count-1;j++) grades[j]=grades[j+1];
            grade_count--; i--;
        }
    }
    for (int i=idx;i<course_count-1;i++) courses[i]=courses[i+1];
    course_count--;
    save_courses(); save_regs(); save_grades();
    printf("Course removed and registrations & grades cleaned.\n"); pause_console();
}

void admin_view_courses() {
    print_box("Course List");
    print_courses_table();
    pause_console();
}

void admin_view_students() {
    print_box("Students");
    printf("---------------------------------------------------------------------------------\n");
    printf("| %-10s | %-25s | %-4s | %-4s | %-6s | %-6s |\n", "StudentID", "Name", "Year", "Sem", "Dept", "Creds");
    printf("---------------------------------------------------------------------------------\n");
    for (int i=0;i<student_count;i++) {
        Student *s = &students[i];
        printf("| %-10s | %-25s | %-4d | %-4d | %-6s | %-6d |\n",
               s->id, s->name, s->year, s->semester, s->dept, s->earned_credits);
    }
    printf("---------------------------------------------------------------------------------\n");
    pause_console();
}

void admin_add_student() {
    Student s;
    char temp[MAX_LINE];
    printf("Enter Student ID: "); fgets(temp, MAX_ID, stdin); trim_newline(temp); strncpy(s.id,temp,MAX_ID); s.id[MAX_ID-1]=0;
    if (find_student_index(s.id)>=0) { printf("Student already exists.\n"); pause_console(); return; }
    printf("Enter name: "); fgets(s.name, MAX_NAME, stdin); trim_newline(s.name);
    printf("Enter password: "); fgets(s.password, 64, stdin); trim_newline(s.password);
    printf("Enter year (e.g., 3): "); scanf("%d", &s.year); while(getchar()!='\n');
    printf("Enter semester (e.g., 5): "); scanf("%d", &s.semester); while(getchar()!='\n');
    printf("Enter dept (ICT, M&C, EVD): "); fgets(s.dept, MAX_DEPT, stdin); trim_newline(s.dept);
    s.earned_credits = 0;
    students[student_count++] = s;
    save_students();
    printf("Student added.\n"); pause_console();
}

void admin_modify_student() {
    char id[MAX_ID];
    printf("Enter Student ID to modify: "); fgets(id, MAX_ID, stdin); trim_newline(id);
    int idx = find_student_index(id);
    if (idx<0) { printf("Student not found.\n"); pause_console(); return; }
    Student *s = &students[idx];
    char tmp[MAX_LINE];
    printf("Enter new name (blank to keep): "); fgets(tmp, MAX_LINE, stdin); trim_newline(tmp); if (strlen(tmp)) strncpy(s->name, tmp, MAX_NAME);
    printf("Enter new password (blank to keep): "); fgets(tmp, MAX_LINE, stdin); trim_newline(tmp); if (strlen(tmp)) strncpy(s->password, tmp, 64);
    printf("Enter year (-1 to keep): "); int v; if (scanf("%d", &v)==1){ if (v>0) s->year = v; } while(getchar()!='\n');
    printf("Enter semester (-1 to keep): "); if (scanf("%d", &v)==1){ if (v>0) s->semester = v; } while(getchar()!='\n');
    printf("Enter dept (blank to keep): "); fgets(tmp, MAX_LINE, stdin); trim_newline(tmp); if (strlen(tmp)) strncpy(s->dept, tmp, MAX_DEPT);
    save_students();
    printf("Student updated.\n"); pause_console();
}

void admin_remove_student() {
    char id[MAX_ID];
    printf("Enter Student ID to remove: "); fgets(id, MAX_ID, stdin); trim_newline(id);
    int idx = find_student_index(id);
    if (idx<0) { printf("Not found.\n"); pause_console(); return; }
    for (int i=idx;i<student_count-1;i++) students[i] = students[i+1];
    student_count--;
    /* remove registrations */
    for (int i=0;i<reg_count;i++) {
        if (strcmp(regs[i].student_id, id)==0) {
            for (int j=i;j<reg_count-1;j++) regs[j]=regs[j+1];
            reg_count--; i--;
        }
    }
    /* remove grades */
    for (int i=0;i<grade_count;i++) {
        if (strcmp(grades[i].student_id, id)==0) {
            for (int j=i;j<grade_count-1;j++) grades[j]=grades[j+1];
            grade_count--; i--;
        }
    }
    save_students(); save_regs(); save_grades();
    printf("Student removed and registrations & grades cleaned.\n"); pause_console();
}

void admin_search_student() {
    char key[MAX_LINE];
    printf("Enter Student ID or Name (partial allowed): "); fgets(key, MAX_LINE, stdin); trim_newline(key);
    printf("Search results:\n");
    printf("---------------------------------------------------------------------------------\n");
    printf("| %-10s | %-25s | %-4s | %-4s | %-6s | %-6s |\n", "StudentID", "Name", "Year", "Sem", "Dept", "Creds");
    printf("---------------------------------------------------------------------------------\n");
    for (int i=0;i<student_count;i++) {
        if (strstr(students[i].id, key) || strstr(students[i].name, key)) {
            Student *s = &students[i];
            printf("| %-10s | %-25s | %-4d | %-4d | %-6s | %-6d |\n",
                   s->id, s->name, s->year, s->semester, s->dept, s->earned_credits);
        }
    }
    printf("---------------------------------------------------------------------------------\n");
    pause_console();
}

int cmp_name(const void *a, const void *b) {
    Student *sa = (Student*)a; Student *sb=(Student*)b;
    return strcmp(sa->name, sb->name);
}
int cmp_id(const void *a, const void *b) {
    Student *sa = (Student*)a; Student *sb=(Student*)b;
    return strcmp(sa->id, sb->id);
}

void admin_sort_students_by_name() {
    qsort(students, student_count, sizeof(Student), cmp_name);
    save_students();
    printf("Sorted by name.\n"); pause_console();
}

void admin_sort_students_by_id() {
    qsort(students, student_count, sizeof(Student), cmp_id);
    save_students();
    printf("Sorted by ID.\n"); pause_console();
}

void admin_view_course_enrollments() {
    char code[MAX_CODE];
    printf("Enter course code to view enrollments: "); fgets(code, MAX_CODE, stdin); trim_newline(code);
    int idx = find_course_index(code);
    if (idx<0) { printf("Course not found.\n"); pause_console(); return; }
    printf("Students enrolled in %s:\n", code);
    for (int i=0;i<reg_count;i++) {
        if (strcmp(regs[i].course_code, code)==0) {
            int si = find_student_index(regs[i].student_id);
            if (si>=0) printf(" - %s (%s)\n", students[si].name, students[si].id);
        }
    }
    pause_console();
}

/* ---------- Grade & GPA features ---------- */

/* Admin assigns/updates a grade in DRAFT state by default.
   Admin provides: student_id, course_code, letter (A/B+/B/C/D/F), optionally marks (or -1).
   If grade exists, update letter/points/marks; published flag preserved unless re-published explicitly.
*/
void admin_assign_grade() {
    char sid[MAX_ID], code[MAX_CODE], letter_in[8];
    int marks = -1;
    printf("Enter Student ID: "); fgets(sid, MAX_ID, stdin); trim_newline(sid);
    int si = find_student_index(sid);
    if (si<0) { printf("Student not found.\n"); pause_console(); return; }
    printf("Enter Course Code: "); fgets(code, MAX_CODE, stdin); trim_newline(code);
    int ci = find_course_index(code);
    if (ci<0) { printf("Course not found.\n"); pause_console(); return; }
    printf("Enter Letter Grade (A, B+, B, C, D, F): "); fgets(letter_in, 8, stdin); trim_newline(letter_in);
    /* normalize letter */
    for (int i=0;i<(int)strlen(letter_in);i++) letter_in[i] = (char)toupper(letter_in[i]);
    printf("Enter numeric marks (0-100) or -1 if none: "); if (scanf("%d",&marks)!=1) { while(getchar()!='\n'); printf("Invalid input.\n"); pause_console(); return; } while(getchar()!='\n');
    int gi = find_grade_index(sid, code);
    int pts = letter_to_points(letter_in);
    if (gi>=0) {
        /* existing grade */
        Grade *g = &grades[gi];
        int prev_pub = g->published;
        char prev_letter[4]; strncpy(prev_letter, g->letter, 4); prev_letter[3]=0;
        int prev_points = g->points;
        int prev_published = g->published;
        g->points = pts;
        strncpy(g->letter, letter_in, 3); g->letter[3]=0;
        g->marks = marks;
        /* if previously published, adjust earned_credits if pass/fail changed */
        if (prev_published == 1) {
            int was_pass = !(strcmp(prev_letter, "F")==0);
            int now_pass = !(strcmp(g->letter, "F")==0);
            if (!was_pass && now_pass) {
                students[si].earned_credits += courses[ci].credits;
                save_students();
            } else if (was_pass && !now_pass) {
                students[si].earned_credits -= courses[ci].credits;
                if (students[si].earned_credits < 0) students[si].earned_credits = 0;
                save_students();
            }
        }
        printf("Grade updated. Current status: %s\n", g->published? "Published":"Draft");
    } else {
        if (grade_count >= MAX_GRADES) { printf("Grades storage full.\n"); pause_console(); return; }
        Grade g;
        strncpy(g.student_id, sid, MAX_ID); g.student_id[MAX_ID-1]=0;
        strncpy(g.course_code, code, MAX_CODE); g.course_code[MAX_CODE-1]=0;
        strncpy(g.letter, letter_in, 3); g.letter[3]=0;
        g.points = pts;
        g.marks = marks;
        g.published = 0; /* draft by default */
        grades[grade_count++] = g;
        printf("Grade recorded as draft. Use 'Publish Grades' to apply credits.\n");
    }
    save_grades();
    pause_console();
}

/* Publish all draft grades: for each draft grade, if not published, apply credits if letter != "F",
   and mark published=1. If grade references missing student/course, we still mark published but don't award credits.
*/
void admin_publish_grades() {
    int updated = 0;
    for (int i=0;i<grade_count;i++) {
        if (grades[i].published == 0) {
            int si = find_student_index(grades[i].student_id);
            int ci = find_course_index(grades[i].course_code);
            /* Award credits only if not F and course exists and student exists */
            if (si >= 0 && ci >= 0) {
                if (strcmp(grades[i].letter, "F") != 0) {
                    students[si].earned_credits += courses[ci].credits;
                }
            }
            grades[i].published = 1;
            updated++;
        }
    }
    if (updated>0) {
        save_grades();
        save_students();
    }
    printf("Publish complete. %d draft grades published.\n", updated);
    pause_console();
}


/* Generate student report console */
void admin_generate_student_report() {
    char sid[MAX_ID];
    printf("Enter Student ID to generate report: "); fgets(sid, MAX_ID, stdin); trim_newline(sid);
    int si = find_student_index(sid);
    if (si<0) { printf("Student not found.\n"); pause_console(); return; }
    Student *s = &students[si];

    printf("---- Student Report ----\n");
    printf("ID   : %s\n", s->id);
    printf("Name : %s\n", s->name);
    printf("Dept : %s | Year: %d | Sem: %d\n", s->dept, s->year, s->semester);
    printf("Earned Credits: %d\n", s->earned_credits);

    int reg_credits = student_total_registered_credits(sid);
    printf("Currently Registered Credits: %d\n", reg_credits);

    printf("\nRegistered Courses (with grades if any):\n");
    printf("Code     | Name                             | Credits | Timeslot     | Letter | Publ\n");
    printf("---------------------------------------------------------------------------------------------\n");

    for (int i=0; i<reg_count; i++) {
        if (strcmp(regs[i].student_id, sid) == 0) {

            int ci = find_course_index(regs[i].course_code);
            if (ci >= 0) {

                int gi = find_grade_index(sid, courses[ci].code);

                int marks = (gi >= 0) ? grades[gi].marks : -1;
                char *letter = (gi >= 0) ? grades[gi].letter : "-";
                int pub = (gi >= 0) ? grades[gi].published : 0;

                /* FIXED MARKS PRINTING */
                printf("%-8s | %-32s | %-7d | %-11s  | %-6s | %-3s\n",
                       courses[ci].code,
                       courses[ci].name,
                       courses[ci].credits,
                       courses[ci].timeslot,
                       letter,
                       pub ? "Y" : "N");

                /* PRINT DETAILS */
                if (gi >= 0)
                    printf("           Marks: %d | Letter: %s | Published: %s\n",
                           grades[gi].marks,
                           grades[gi].letter,
                           grades[gi].published ? "Yes" : "No");
                else
                    printf("           Marks: N/A | Letter: N/A | Published: No\n");
            }
        }
    }

    printf("---------------------------------------------------------------------------------------------\n");
    pause_console();
}

/* Export student report to TXT */
void admin_export_student_report_txt() {//find error in gradecard
    char sid[MAX_ID];
    printf("Enter Student ID to export report (.txt): "); fgets(sid, MAX_ID, stdin); trim_newline(sid);
    int si = find_student_index(sid);
    if (si<0) { printf("Student not found.\n"); pause_console(); return; }
    char filename[128]; snprintf(filename, sizeof(filename), "student_report_%s.txt", sid);
    FILE *f = fopen(filename, "w");
    if (!f) { printf("Unable to open file for writing.\n"); pause_console(); return; }
    Student *s = &students[si];
    fprintf(f, "---- Student Report ----\n");
    fprintf(f, "ID   : %s\n", s->id);
    fprintf(f, "Name : %s\n", s->name);
    fprintf(f, "Dept : %s | Year: %d | Sem: %d\n", s->dept, s->year, s->semester);
    fprintf(f, "Earned Credits: %d\n", s->earned_credits);
    int reg_credits = student_total_registered_credits(sid);
    fprintf(f, "Currently Registered Credits: %d\n", reg_credits);
    fprintf(f, "\nRegistered Courses:\n");
    fprintf(f, "Code | Name | Credits | Timeslot | Letter | Published\n");
    fprintf(f, "------------------------------------------------------------\n");
    for (int i=0;i<reg_count;i++) {
        if (strcmp(regs[i].student_id, sid)==0) {
            int ci = find_course_index(regs[i].course_code);
            if (ci>=0) {
                int gi = find_grade_index(sid, courses[ci].code);
                int marks = (gi>=0)?grades[gi].marks : -1;
                int pub = (gi>=0)?grades[gi].published : 0;
                char *letter = (gi>=0)?grades[gi].letter : "-";
                fprintf(f, "%s | %s | %d | %s | %s | %s\n",
                        courses[ci].code, courses[ci].name, courses[ci].credits, courses[ci].timeslot, letter, pub? "Yes":"No");
                if (gi>=0) fprintf(f, "    Marks: %d\n", grades[gi].marks);
                else fprintf(f, "    Marks: N/A\n");
            }
        }
    }
    fclose(f);
    printf("Student report exported to %s\n", filename);
    pause_console();
}

/* Export course report */
void admin_export_course_report_txt() {
    char code[MAX_CODE];
    printf("Enter Course code to export (.txt): "); fgets(code, MAX_CODE, stdin); trim_newline(code);
    int ci = find_course_index(code);
    if (ci<0) { printf("Course not found.\n"); pause_console(); return; }
    char filename[128];
    snprintf(filename, sizeof(filename), "course_report_%s.txt", code);
    FILE *f = fopen(filename, "w");
    if (!f) { printf("Unable to open file for writing.\n"); pause_console(); return; }
    Course *c = &courses[ci];
    fprintf(f, "---- Course Report ----\n");
    fprintf(f, "Code: %s\nName: %s\nDept: %s\nCredits: %d\nCapacity: %d\nEnrolled: %d\nTimeslot: %s\nInstructor: %s\n\n",
            c->code, c->name, c->dept, c->credits, c->capacity, c->enrolled, c->timeslot, c->instructor[0]?c->instructor:"-");
    fprintf(f, "Enrolled Students:\n");
    for (int i=0;i<reg_count;i++) {
        if (strcmp(regs[i].course_code, code)==0) {
            int si = find_student_index(regs[i].student_id);
            if (si>=0) {
                int gi = find_grade_index(students[si].id, code);
                int marks = (gi>=0)?grades[gi].marks : -1;
                int pub = (gi>=0)?grades[gi].published : 0;
                char *letter = (gi>=0)?grades[gi].letter : "-";
                fprintf(f, "%s | %s | Marks: %s | Letter: %s | Published: %s\n",
                        students[si].id, students[si].name, (marks>=0)? "see below":"N/A", letter, pub? "Yes":"No");
                if (gi>=0) fprintf(f, "    Marks: %d\n", grades[gi].marks);
            }
        }
    }
    fclose(f);
    printf("Course report exported to %s\n", filename);
    pause_console();
}

/* ---------- Student ---------- */

void student_menu(const char *student_id) {
    while (1) {
        system("clear||cls");
        int idx = find_student_index(student_id);
        if (idx<0) return;
        char title[256];
        sprintf(title, "STUDENT MENU - %s (%s)", students[idx].name, students[idx].id);
        print_box(title);
        printf("1. View Profile\n");
        printf("2. Update Profile\n");
        printf("3. View Available Courses (dept-filtered)\n");
        printf("4. Register for a Course\n");
        printf("5. Deregister from a Course\n");
        printf("6. View Timetable\n");
        printf("7. View Registered Courses and Credits\n");
        printf("8. View Grade Card & GPA\n");
        printf("9. Logout\n");
        printf("Choose option: ");
        int opt = 0;
        if (scanf("%d",&opt)!=1) { while(getchar()!='\n'); continue; }
        while(getchar()!='\n');
        if (opt==1) student_view_profile(student_id);
        else if (opt==2) student_update_profile(student_id);
        else if (opt==3) student_view_available_courses(student_id);
        else if (opt==4) student_register_course(student_id);
        else if (opt==5) student_deregister_course(student_id);
        else if (opt==6) student_view_timetable(student_id);
        else if (opt==7) {
            int tot = student_total_registered_credits(student_id);
            printf("Currently registered credits: %d / %d\n", tot, CREDIT_LIMIT);
            printf("Registered courses:\n");
            for (int i=0;i<reg_count;i++) {
                if (strcmp(regs[i].student_id, student_id)==0) {
                    int ci = find_course_index(regs[i].course_code);
                    if (ci>=0) {
                        Course *c = &courses[ci];
                        printf(" - %s (%s) | Credits: %d | Timeslot: %s\n", c->name, c->code, c->credits, c->timeslot);
                    }
                }
            }
            pause_console();
        } else if (opt==8) student_view_gradecard_and_gpa(student_id);
        else if (opt==9) break;
        else { printf("Invalid.\n"); pause_console(); }
    }
}

void student_view_profile(const char *student_id) {
    int idx = find_student_index(student_id);
    if (idx<0) return;
    Student *s = &students[idx];
    print_box("PROFILE");
    printf("ID      : %s\n", s->id);
    printf("Name    : %s\n", s->name);
    printf("Year    : %d\n", s->year);
    printf("Semester: %d\n", s->semester);
    printf("Dept    : %s\n", s->dept);
    printf("Earned Credits: %d\n", s->earned_credits);
    pause_console();
}

void student_update_profile(const char *student_id) {
    int idx = find_student_index(student_id);
    if (idx<0) return;
    Student *s = &students[idx];
    char tmp[MAX_LINE];
    printf("Enter new name (blank to keep): "); fgets(tmp, MAX_LINE, stdin); trim_newline(tmp); if (strlen(tmp)) strncpy(s->name,tmp,MAX_NAME);
    printf("Enter new password (blank to keep): "); fgets(tmp, MAX_LINE, stdin); trim_newline(tmp); if (strlen(tmp)) strncpy(s->password,tmp,64);
    printf("Enter new year (-1 to keep): "); int v; if (scanf("%d",&v)==1){ if (v>0) s->year=v; } while(getchar()!='\n');
    printf("Enter new semester (-1 to keep): "); if (scanf("%d",&v)==1){ if (v>0) s->semester=v; } while(getchar()!='\n');
    printf("Enter new dept (blank to keep): "); fgets(tmp, MAX_LINE, stdin); trim_newline(tmp); if (strlen(tmp)) strncpy(s->dept,tmp,MAX_DEPT);
    save_students();
    printf("Profile updated.\n"); pause_console();
}

void student_view_available_courses(const char *student_id) {
    int idx = find_student_index(student_id);
    if (idx<0) return;
    print_box("Available Courses (for your department)");
    print_courses_table_filtered_by_dept(students[idx].dept);
    pause_console();
}

/* Registration with smart timeslot clash detection */
void student_register_course(const char *student_id) {
    char code[MAX_CODE];
    printf("Enter course code to register: "); fgets(code, MAX_CODE, stdin); trim_newline(code);
    int ci = find_course_index(code);
    if (ci<0) { printf("Course not found.\n"); pause_console(); return; }
    Course *c = &courses[ci];
    int si = find_student_index(student_id);
    if (si<0) return;
    Student *s = &students[si];
    /* department check */
    if (!(strcmp(c->dept, "ALL")==0 || strcmp(c->dept, s->dept)==0)) {
        printf("Course restricted to %s department. You belong to %s. Cannot register.\n", c->dept, s->dept);
        pause_console(); return;
    }
    if (is_registered(student_id, code)) {
        printf("Already registered in this course.\n"); pause_console(); return;
    }
    if (c->enrolled >= c->capacity) {
        printf("No seats available.\n"); pause_console(); return;
    }
    int current_credits = student_total_registered_credits(student_id);
    if (current_credits + c->credits > CREDIT_LIMIT) {
        printf("Registering this course would exceed credit limit (%d). Current: %d\n", CREDIT_LIMIT, current_credits);
        pause_console(); return;
    }
    /* timeslot clash detection */
    for (int i=0;i<reg_count;i++) {
        if (strcmp(regs[i].student_id, student_id)==0) {
            int ci2 = find_course_index(regs[i].course_code);
            if (ci2>=0) {
                if (timeslot_overlap(c->timeslot, courses[ci2].timeslot)) {
                    printf("Timetable clash with %s (%s). Cannot register.\n", courses[ci2].code, courses[ci2].timeslot);
                    pause_console();
                    return;
                }
            }
        }
    }
    add_registration(student_id, code);
    c->enrolled++;
    save_courses();
    printf("Registered successfully.\n");
    pause_console();
}

void student_deregister_course(const char *student_id) {
    char code[MAX_CODE];
    printf("Enter course code to deregister: "); fgets(code, MAX_CODE, stdin); trim_newline(code);
    if (!is_registered(student_id, code)) {
        printf("You are not registered for this course.\n"); pause_console(); return;
    }
    int ci = find_course_index(code);
    if (ci>=0) {
        if (courses[ci].enrolled>0) courses[ci].enrolled--;
        save_courses();
    }
    remove_registration(student_id, code);
    printf("Deregistered successfully.\n");
    pause_console();
}

void student_view_timetable(const char *student_id) {
    print_box("Your Timetable");
    printf("%-10s | %-30s | %-6s | %-12s | %-12s\n", "Code", "Course Name", "Credits", "Timeslot", "Instructor");
    printf("------------------------------------------------------------------------------------------\n");
    for (int i=0;i<reg_count;i++) {
        if (strcmp(regs[i].student_id, student_id)==0) {
            int ci = find_course_index(regs[i].course_code);
            if (ci>=0) {
                Course *c = &courses[ci];
                printf("%-10s | %-30s | %-6d | %-12s | %-12s\n", c->code, c->name, c->credits, c->timeslot, c->instructor[0]?c->instructor:"-");
            }
        }
    }
    printf("------------------------------------------------------------------------------------------\n");
    pause_console();
}

/* Student gradecard and GPA calculation (published grades only) */
void student_view_gradecard_and_gpa(const char *student_id) {
    print_box("Grade Card & GPA");
    int si = find_student_index(student_id);
    if (si<0) return;
    printf("Student: %s (%s)\n", students[si].name, students[si].id);
    printf("-------------------------------------------------------------\n");
    printf("%-8s | %-30s | %-6s | %-5s | %-6s\n", "Code", "Course Name", "Credits", "Letter", "Points");
    printf("-------------------------------------------------------------\n");
    double total_points_credits = 0.0;
    int total_credits_for_gpa = 0;
    for (int i=0;i<grade_count;i++) {
        if (strcmp(grades[i].student_id, student_id)==0 && grades[i].published==1) {
            int ci = find_course_index(grades[i].course_code);
            int credits = (ci>=0)?courses[ci].credits:0;
            printf("%-8s | %-30s | %-6d | %-5s | %-6d\n",
                   grades[i].course_code,
                   (ci>=0)?courses[ci].name : "(Not in catalog)",
                   credits,
                   grades[i].letter,
                   grades[i].points);
            total_points_credits += (double)grades[i].points * (double)credits;
            total_credits_for_gpa += credits;
        }
    }
    printf("-------------------------------------------------------------\n");
    if (total_credits_for_gpa > 0) {
        double gpa = total_points_credits / (double)total_credits_for_gpa;
        printf("GPA (weighted by credits) : %.3f\n", gpa);
    } else {
        printf("No published grades yet. GPA unavailable.\n");
    }
    printf("Earned Credits: %d\n", students[si].earned_credits);
    pause_console();
}

/* ---------- Remaining helpers ---------- */
/* For brevity, many helper functions already implemented above. They are included to ensure this file is self-contained. */

/* (Already defined earlier in the file) */

/* ---------- End of File ---------- */
