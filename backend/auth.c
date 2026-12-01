#include "auth.h"
#include "storage.h"
#include <string.h>

User* auth_login(Database* db, const char* username, const char* password) {
    if (!db || !username || !password) return NULL;
    for (int i = 0; i < db->user_count; i++) {
        if (strcmp(db->users[i].username, username) == 0 &&
            strcmp(db->users[i].password, password) == 0) {
            db->current_user = &db->users[i];
            return db->current_user;
        }
    }
    return NULL;
}

bool auth_register(Database* db, const char* username, const char* password,
                   const char* name, const char* phone, UserRole role, ConcessionType conc) {
    if (!db || !username || !password || !name) return false;
    if (db->user_count >= MAX_USERS) return false;

    if (db_find_user_by_username(db, username) != NULL) {
        return false;
    }

    User u;
    memset(&u, 0, sizeof(User));
    u.id = db->user_count + 1;
    strncpy(u.username, username, sizeof(u.username) - 1);
    strncpy(u.password, password, sizeof(u.password) - 1);
    strncpy(u.name, name, sizeof(u.name) - 1);
    strncpy(u.phone, phone ? phone : "", sizeof(u.phone) - 1);
    u.role = role;
    u.concession = conc;

    db->users[db->user_count++] = u;
    storage_save_all(db);
    return true;
}

void auth_logout(Database* db) {
    if (db) {
        db->current_user = NULL;
    }
}
