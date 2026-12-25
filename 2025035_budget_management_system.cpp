// Personal Expense & Budget Management System
// CS-214 DSA Semester Project - Abdullah (2025035)
// Admin login -> username: admin, password: admin123
#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cctype>
using namespace std;
const int MAX_EXPENSES = 500;
const int MAX_USERS = 100;
const int NUM_CATEGORIES = 5;
const string ADMIN_NAME = "admin";
const string ADMIN_PASS = "admin123";
string categoryNames[NUM_CATEGORIES] = {"Food", "Transport", "Shopping", "Education", "Other"};
double categoryTotals[NUM_CATEGORIES];
// One expense record. Also works as a node of the singly linked list (next pointer).
class Expense {
public:
    int id, category, day, month, year;
    double amount;
    string description;
    Expense* next;
    Expense() { id = 0; amount = 0; category = 0; day = 0; month = 0; year = 0; next = NULL; }
};
// One node of the undo stack (also a linked list). operation: 1 = expense was added, 2 = expense was deleted.
class StackNode {
public:
    int operation;
    Expense data;
    StackNode* next;
    StackNode() { operation = 0; next = NULL; }
};
Expense* head = NULL;
StackNode* top = NULL;
Expense sortArray[MAX_EXPENSES];
int expenseCount = 0;
int nextId = 1;
double budget = 0;
string currentUser = "";
// ---------- small input helpers (stop the program from breaking on wrong input) ----------
int getInt(string prompt) {
    int x;
    cout << prompt;
    while (!(cin >> x)) {
        if (cin.eof()) exit(0);
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "Invalid number. " << prompt;
    }
    cin.ignore(1000, '\n');
    return x;
}
double getDouble(string prompt) {
    double x;
    cout << prompt;
    while (!(cin >> x)) {
        if (cin.eof()) exit(0);
        cin.clear();
        cin.ignore(1000, '\n');
        cout << "Invalid number. " << prompt;
    }
    cin.ignore(1000, '\n');
    return x;
}
void readDate(int& d, int& m, int& y) {
    do { d = getInt("Day (1-31): "); } while (d < 1 || d > 31);
    do { m = getInt("Month (1-12): "); } while (m < 1 || m > 12);
    do { y = getInt("Year (2000-2100): "); } while (y < 2000 || y > 2100);
}
void printExpense(const Expense& e) {
    cout << "ID: " << e.id << " | " << e.amount << " | " << categoryNames[e.category] << " | "
         << e.day << "/" << e.month << "/" << e.year << " | " << e.description << endl;
}
int dateValue(const Expense& e) { return e.year * 10000 + e.month * 100 + e.day; } // 15/3/2026 -> 20260315, so dates compare as plain numbers
// ---------- Feature 6: stack (linked list) used for undo ----------
bool isStackEmpty() { return top == NULL; }
void push(int op, Expense e) {
    StackNode* n = new StackNode();
    n->operation = op;
    n->data = e;
    n->next = top; // new node goes on top
    top = n;
}
StackNode pop() { // caller must check isStackEmpty() first
    StackNode* t = top;
    StackNode item = *t; // keep a copy to return
    top = top->next;
    delete t;
    return item;
}
// ---------- linked list helpers ----------
void appendExpense(Expense e) { // insert at the END of the linked list
    Expense* node = new Expense(e);
    node->next = NULL;
    if (head == NULL) head = node;
    else {
        Expense* t = head;
        while (t->next != NULL) t = t->next; // walk to the last node
        t->next = node;
    }
    expenseCount++;
}
bool removeExpenseById(int id, Expense& removed) { // unlink and delete the node with this id
    Expense* cur = head;
    Expense* prev = NULL;
    while (cur != NULL && cur->id != id) { prev = cur; cur = cur->next; }
    if (cur == NULL) return false;
    removed = *cur; // give a copy back (needed for undo)
    removed.next = NULL;
    if (prev == NULL) head = cur->next; // deleting the first node
    else prev->next = cur->next; // skip over the deleted node
    delete cur;
    expenseCount--;
    return true;
}
Expense* findById(int id) { // linear search
    Expense* t = head;
    while (t != NULL) {
        if (t->id == id) return t;
        t = t->next;
    }
    return NULL;
}
void clearData() { // runs on logout so the next user starts clean
    while (head != NULL) { Expense* t = head; head = head->next; delete t; }
    while (!isStackEmpty()) pop();
    expenseCount = 0;
    nextId = 1;
    budget = 0;
    currentUser = "";
}
// ---------- Feature 7: file handling (expenses + budget) ----------
void saveExpenses() { // one line per expense: id amount category day month year description
    string fname = currentUser + "_expenses.txt";
    ofstream f(fname.c_str());
    f << fixed << setprecision(2);
    Expense* t = head;
    while (t != NULL) {
        f << t->id << " " << t->amount << " " << t->category << " " << t->day << " " << t->month << " " << t->year << " " << t->description << endl;
        t = t->next;
    }
}
void loadExpenses() {
    string fname = currentUser + "_expenses.txt";
    ifstream f(fname.c_str());
    int id, cat, d, m, y;
    double amt;
    while (f >> id >> amt >> cat >> d >> m >> y) {
        Expense e;
        getline(f, e.description); // rest of the line is the description
        if (!e.description.empty() && e.description[0] == ' ') e.description = e.description.substr(1);
        e.id = id; e.amount = amt; e.category = cat; e.day = d; e.month = m; e.year = y;
        appendExpense(e);
        if (id >= nextId) nextId = id + 1; // keep new ids unique
    }
}
void saveBudget() {
    string fname = currentUser + "_budget.txt";
    ofstream f(fname.c_str());
    f << fixed << setprecision(2) << budget << endl;
}
void loadBudget() {
    budget = 0;
    string fname = currentUser + "_budget.txt";
    ifstream f(fname.c_str());
    f >> budget;
}
// ---------- Feature 1: registration / login ----------
void showMainMenu() {
    cout << "\n===== PERSONAL EXPENSE & BUDGET MANAGER =====\n";
    cout << "1. Login\n2. Register\n3. Exit\n";
}
int readUsers(string names[], string passes[]) { // reads users.txt into two arrays, returns how many users
    ifstream f("users.txt");
    int n = 0;
    while (n < MAX_USERS && f >> names[n] >> passes[n]) n++;
    return n;
}
void registerUser() {
    string names[MAX_USERS], passes[MAX_USERS];
    string u, p;
    cout << "New username (letters/digits only): ";
    cin >> u;
    cout << "Password (no spaces): ";
    cin >> p;
    cin.ignore(1000, '\n');
    for (int i = 0; i < (int)u.length(); i++)
        if (!isalnum((unsigned char)u[i])) { cout << "Username must have only letters and digits.\n"; return; }
    int n = readUsers(names, passes);
    bool taken = (u == ADMIN_NAME);
    for (int i = 0; i < n; i++) if (names[i] == u) taken = true;
    if (taken) { cout << "Username already taken.\n"; return; }
    if (n >= MAX_USERS) { cout << "User limit reached.\n"; return; }
    ofstream f("users.txt", ios::app);
    f << u << " " << p << endl;
    cout << "Registered successfully. You can login now.\n";
}
int loginUser() { // returns 0 = failed, 1 = user, 2 = admin
    string names[MAX_USERS], passes[MAX_USERS];
    string u, p;
    cout << "Username: ";
    cin >> u;
    cout << "Password: ";
    cin >> p;
    cin.ignore(1000, '\n');
    if (u == ADMIN_NAME && p == ADMIN_PASS) { currentUser = u; return 2; }
    int n = readUsers(names, passes);
    for (int i = 0; i < n; i++)
        if (names[i] == u && passes[i] == p) { currentUser = u; return 1; }
    cout << "Wrong username or password.\n";
    return 0;
}
void viewAllUsers() {
    string names[MAX_USERS], passes[MAX_USERS];
    int n = readUsers(names, passes);
    if (n == 0) { cout << "No registered users.\n"; return; }
    for (int i = 0; i < n; i++) cout << (i + 1) << ". " << names[i] << endl;
}
void deleteUser() {
    string names[MAX_USERS], passes[MAX_USERS];
    string u;
    int n = readUsers(names, passes);
    cout << "Username to delete: ";
    cin >> u;
    cin.ignore(1000, '\n');
    bool found = false;
    for (int i = 0; i < n; i++) if (names[i] == u) found = true;
    if (!found) { cout << "User not found.\n"; return; }
    ofstream f("users.txt"); // rewrite the file without that user
    for (int i = 0; i < n; i++) if (names[i] != u) f << names[i] << " " << passes[i] << endl;
    f.close();
    string a = u + "_expenses.txt";
    string b = u + "_budget.txt";
    remove(a.c_str()); // also delete that user's data files
    remove(b.c_str());
    cout << "User deleted.\n";
}
// ---------- Feature 2: expense management ----------
int selectCategory() {
    for (int i = 0; i < NUM_CATEGORIES; i++) cout << (i + 1) << ". " << categoryNames[i] << endl;
    int c;
    do { c = getInt("Select category (1-5): "); } while (c < 1 || c > NUM_CATEGORIES);
    return c - 1; // array index 0..4
}
void addExpense() {
    if (expenseCount >= MAX_EXPENSES) { cout << "Expense list is full.\n"; return; }
    Expense e;
    e.id = nextId++;
    do { e.amount = getDouble("Amount: "); } while (e.amount <= 0);
    do { cout << "Description: "; getline(cin, e.description); } while (e.description.empty());
    e.category = selectCategory();
    readDate(e.day, e.month, e.year);
    appendExpense(e);
    push(1, e); // remember "added" so it can be undone
    saveExpenses();
    cout << "Expense added with ID " << e.id << endl;
}
void displayAllExpenses() {
    if (head == NULL) { cout << "No expenses recorded.\n"; return; }
    Expense* t = head;
    while (t != NULL) { printExpense(*t); t = t->next; } // traverse the list
}
void updateExpense() {
    int id = getInt("Enter expense ID to update: ");
    Expense* e = findById(id);
    if (e == NULL) { cout << "Expense not found.\n"; return; }
    printExpense(*e);
    cout << "1. Amount\n2. Description\n3. Category\n4. Date\n";
    int c = getInt("What to change: ");
    if (c == 1) { do { e->amount = getDouble("New amount: "); } while (e->amount <= 0); }
    else if (c == 2) { do { cout << "New description: "; getline(cin, e->description); } while (e->description.empty()); }
    else if (c == 3) e->category = selectCategory();
    else if (c == 4) readDate(e->day, e->month, e->year);
    else { cout << "Invalid choice.\n"; return; }
    saveExpenses();
    cout << "Expense updated.\n";
}
void deleteExpense() {
    int id = getInt("Enter expense ID to delete: ");
    Expense removed;
    if (removeExpenseById(id, removed)) {
        push(2, removed); // remember "deleted" (with the data) so it can be undone
        saveExpenses();
        cout << "Expense deleted.\n";
    } else cout << "Expense not found.\n";
}
// ---------- Feature 3: searching and sorting ----------
void searchById() {
    int id = getInt("Enter expense ID: ");
    Expense* e = findById(id);
    if (e == NULL) cout << "Expense not found.\n";
    else printExpense(*e);
}
void searchByCategory() {
    int c = selectCategory();
    bool found = false;
    Expense* t = head;
    while (t != NULL) {
        if (t->category == c) { printExpense(*t); found = true; }
        t = t->next;
    }
    if (!found) cout << "No expenses found in this category.\n";
}
void searchByDate() {
    int d, m, y;
    readDate(d, m, y);
    bool found = false;
    Expense* t = head;
    while (t != NULL) {
        if (t->day == d && t->month == m && t->year == y) { printExpense(*t); found = true; }
        t = t->next;
    }
    if (!found) cout << "No expenses found on this date.\n";
}
int copyListToArray() { // copies every node into sortArray, returns the count
    int n = 0;
    Expense* t = head;
    while (t != NULL && n < MAX_EXPENSES) { sortArray[n] = *t; n++; t = t->next; }
    return n;
}
void bubbleSortByAmount(int n) { // smallest amount first
    for (int i = 0; i < n - 1; i++)
        for (int j = 0; j < n - 1 - i; j++)
            if (sortArray[j].amount > sortArray[j + 1].amount) { // swap neighbours if out of order
                Expense temp = sortArray[j];
                sortArray[j] = sortArray[j + 1];
                sortArray[j + 1] = temp;
            }
}
void insertionSortByDate(int n) { // oldest date first
    for (int i = 1; i < n; i++) {
        Expense key = sortArray[i]; // take the next element...
        int j = i - 1;
        while (j >= 0 && dateValue(sortArray[j]) > dateValue(key)) { // shift bigger dates to the right
            sortArray[j + 1] = sortArray[j];
            j--;
        }
        sortArray[j + 1] = key; // drop it into its place
    }
}
void displayArray(int n) {
    for (int i = 0; i < n; i++) printExpense(sortArray[i]);
}
// ---------- Feature 4: monthly budget ----------
void setBudget() {
    do { budget = getDouble("Enter monthly budget: "); } while (budget <= 0);
    saveBudget();
    cout << "Budget saved.\n";
}
double calculateMonthTotal(Expense* node, int month, int year) { // recursion: this node + total of the rest of the list
    if (node == NULL) return 0; // base case: end of list
    double mine = 0;
    if (node->month == month && node->year == year) mine = node->amount;
    return mine + calculateMonthTotal(node->next, month, year);
}
void checkBudgetWarning(double total) {
    if (budget > 0 && total > budget) cout << "WARNING: You have exceeded your monthly budget!\n";
}
void showRemainingBudget(int month, int year) {
    double total = calculateMonthTotal(head, month, year);
    cout << "Total spent in " << month << "/" << year << ": " << total << endl;
    if (budget <= 0) { cout << "No monthly budget set yet.\n"; return; }
    cout << "Monthly budget: " << budget << endl;
    cout << "Remaining budget: " << (budget - total) << endl;
    checkBudgetWarning(total);
}
// ---------- Feature 5: category-wise summary ----------
void calculateCategoryTotals() {
    for (int i = 0; i < NUM_CATEGORIES; i++) categoryTotals[i] = 0;
    Expense* t = head;
    while (t != NULL) { categoryTotals[t->category] += t->amount; t = t->next; }
}
void showCategorySummary() {
    for (int i = 0; i < NUM_CATEGORIES; i++) cout << categoryNames[i] << ": " << categoryTotals[i] << endl;
}
void findHighestCategory() {
    int best = 0;
    for (int i = 1; i < NUM_CATEGORIES; i++) if (categoryTotals[i] > categoryTotals[best]) best = i;
    if (categoryTotals[best] == 0) cout << "No spending recorded yet.\n";
    else cout << "Highest spending category: " << categoryNames[best] << " (" << categoryTotals[best] << ")\n";
}
// ---------- Feature 6: undo ----------
void undoLastOperation() {
    if (isStackEmpty()) { cout << "Nothing to undo.\n"; return; }
    StackNode last = pop();
    if (last.operation == 1) { // last action was ADD -> remove that expense
        Expense unused;
        removeExpenseById(last.data.id, unused);
        cout << "Undo done: added expense removed.\n";
    } else { // last action was DELETE -> put the expense back
        appendExpense(last.data);
        cout << "Undo done: deleted expense restored.\n";
    }
    saveExpenses();
}
// ---------- menus ----------
void userMenu() {
    int choice = 0;
    int n, m, y;
    do {
        cout << "\n----- USER MENU (" << currentUser << ") -----\n";
        cout << "1. Add expense\n2. View all expenses\n3. Update expense\n4. Delete expense\n";
        cout << "5. Search by ID\n6. Search by category\n7. Search by date\n";
        cout << "8. Sort by amount\n9. Sort by date\n";
        cout << "10. Set/Update monthly budget\n11. Monthly spending & remaining budget\n";
        cout << "12. Category summary\n13. Undo last operation\n14. Logout\n";
        choice = getInt("Enter choice: ");
        switch (choice) {
            case 1: addExpense(); break;
            case 2: displayAllExpenses(); break;
            case 3: updateExpense(); break;
            case 4: deleteExpense(); break;
            case 5: searchById(); break;
            case 6: searchByCategory(); break;
            case 7: searchByDate(); break;
            case 8:
                n = copyListToArray();
                if (n == 0) cout << "No expenses recorded.\n";
                else { bubbleSortByAmount(n); displayArray(n); }
                break;
            case 9:
                n = copyListToArray();
                if (n == 0) cout << "No expenses recorded.\n";
                else { insertionSortByDate(n); displayArray(n); }
                break;
            case 10: setBudget(); break;
            case 11:
                do { m = getInt("Month (1-12): "); } while (m < 1 || m > 12);
                do { y = getInt("Year (2000-2100): "); } while (y < 2000 || y > 2100);
                showRemainingBudget(m, y);
                break;
            case 12:
                calculateCategoryTotals();
                showCategorySummary();
                findHighestCategory();
                break;
            case 13: undoLastOperation(); break;
            case 14: cout << "Logged out.\n"; break;
            default: cout << "Invalid choice.\n";
        }
    } while (choice != 14);
}
void adminMenu() {
    int choice = 0;
    do {
        cout << "\n----- ADMIN MENU -----\n1. View all users\n2. Delete a user\n3. Logout\n";
        choice = getInt("Enter choice: ");
        if (choice == 1) viewAllUsers();
        else if (choice == 2) deleteUser();
        else if (choice == 3) cout << "Logged out.\n";
        else cout << "Invalid choice.\n";
    } while (choice != 3);
}
int main() {
    cout << fixed << setprecision(2); // show money with 2 decimals
    int choice = 0;
    do {
        showMainMenu();
        choice = getInt("Enter choice: ");
        if (choice == 1) {
            int r = loginUser();
            if (r == 1) { loadExpenses(); loadBudget(); userMenu(); clearData(); }
            else if (r == 2) { adminMenu(); currentUser = ""; }
        }
        else if (choice == 2) registerUser();
        else if (choice != 3) cout << "Invalid choice.\n";
    } while (choice != 3);
    cout << "Goodbye!\n";
    return 0;
}