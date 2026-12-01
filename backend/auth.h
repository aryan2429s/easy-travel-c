#ifndef AUTH_H
#define AUTH_H

#include "models.h"

User* auth_login(Database* db, const char* username, const char* password);
bool auth_register(Database* db, const char* username, const char* password,
                   const char* name, const char* phone, UserRole role, ConcessionType conc);
void auth_logout(Database* db);

#endif /* AUTH_H */
