// schedule.cpp
// Proyecto: Schedule básico en C++
// Requisitos:
// - Registro / Login de usuarios (users.txt)
// - Cada usuario tiene su archivo events_<username>.txt
// - Agregar evento (nombre, fecha YYYY-MM-DD, hora HH:MM)
// - Eliminar evento
// - Consultar eventos dentro de un rango de días (1..30) desde hoy
// - Al iniciar sesión: mostrar "Bienvenido a Schedule" y alerta de eventos de hoy
// - Archivos de texto planos como "base de datos"
// Compilar: g++ -std=c++17 schedule.cpp -o schedule

#include <bits/stdc++.h>
#include <filesystem>
#include <ctime>

using namespace std;
namespace fs = std::filesystem;

struct Event {
    string name;
    int year, month, day;
    int hour, minute;
};

string users_db = "users.txt";

///// util helpers /////

bool file_exists(const string &path) {
    return fs::exists(path);
}

// Trim helpers
static inline std::string &ltrim(std::string &s) {
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](unsigned char ch) {
        return !std::isspace(ch);
    }));
    return s;
}
static inline std::string &rtrim(std::string &s) {
    s.erase(std::find_if(s.rbegin(), s.rend(), [](unsigned char ch) {
        return !std::isspace(ch);
    }).base(), s.end());
    return s;
}
static inline std::string &trim(std::string &s) {
    return ltrim(rtrim(s));
}

bool parse_date(const string& s, int &y, int &m, int &d) {
    // Expect YYYY-MM-DD
    if (s.size() != 10) return false;
    try {
        y = stoi(s.substr(0,4));
        if (s[4] != '-') return false;
        m = stoi(s.substr(5,2));
        if (s[7] != '-') return false;
        d = stoi(s.substr(8,2));
    } catch(...) {
        return false;
    }
    if (m < 1 || m > 12) return false;
    if (d < 1 || d > 31) return false;
    return true;
}

bool parse_time(const string& s, int &h, int &mi) {
    // Expect HH:MM
    if (s.size() != 5) return false;
    try {
        h = stoi(s.substr(0,2));
        if (s[2] != ':') return false;
        mi = stoi(s.substr(3,2));
    } catch(...) {
        return false;
    }
    if (h < 0 || h > 23) return false;
    if (mi < 0 || mi > 59) return false;
    return true;
}

time_t to_time_t_date(const Event &e) {
    std::tm tm = {};
    tm.tm_year = e.year - 1900;
    tm.tm_mon = e.month - 1;
    tm.tm_mday = e.day;
    tm.tm_hour = e.hour;
    tm.tm_min = e.minute;
    tm.tm_sec = 0;
    tm.tm_isdst = -1;
    return mktime(&tm);
}

time_t today_midnight_time_t() {
    time_t now = time(nullptr);
    std::tm tm = *localtime(&now);
    tm.tm_hour = 0; tm.tm_min = 0; tm.tm_sec = 0;
    tm.tm_isdst = -1;
    return mktime(&tm);
}

int days_between(time_t from, time_t to) {
    // return number of days from 'from' to 'to' (to - from), rounded down
    double seconds = difftime(to, from);
    int days = static_cast<int>(floor(seconds / (60*60*24) + 0.000001));
    return days;
}

///// User management /////

bool ensure_users_db() {
    if (!file_exists(users_db)) {
        ofstream f(users_db);
        if (!f) return false;
        f.close();
    }
    return true;
}

bool username_exists(const string &username) {
    ifstream f(users_db);
    if (!f) return false;
    string line;
    while (getline(f, line)) {
        trim(line);
        if (line.empty()) continue;
        // format: username:password
        auto pos = line.find(':');
        if (pos == string::npos) continue;
        string u = line.substr(0, pos);
        if (u == username) return true;
    }
    return false;
}

bool register_user(const string &username, const string &password) {
    if (!ensure_users_db()) return false;
    if (username_exists(username)) return false;
    ofstream f(users_db, ios::app);
    if (!f) return false;
    f << username << ":" << password << "\n";
    // create user's events file (empty)
    string events_file = "events_" + username + ".txt";
    ofstream ef(events_file, ios::app);
    ef.close();
    return true;
}

bool login_user(const string &username, const string &password) {
    ifstream f(users_db);
    if (!f) return false;
    string line;
    while (getline(f, line)) {
        trim(line);
        if (line.empty()) continue;
        auto pos = line.find(':');
        if (pos == string::npos) continue;
        string u = line.substr(0,pos);
        string p = line.substr(pos+1);
        if (u == username && p == password) return true;
    }
    return false;
}

///// Events management /////

string events_filename_for(const string &username) {
    return "events_" + username + ".txt";
}

vector<Event> load_events(const string &username) {
    vector<Event> events;
    string fn = events_filename_for(username);
    if (!file_exists(fn)) return events;
    ifstream f(fn);
    string line;
    while (getline(f, line)) {
        trim(line);
        if (line.empty()) continue;
        // format: name|YYYY-MM-DD|HH:MM
        vector<string> parts;
        string cur;
        for (char c : line) {
            if (c == '|') {
                parts.push_back(cur);
                cur.clear();
            } else {
                cur.push_back(c);
            }
        }
        parts.push_back(cur);
        if (parts.size() != 3) continue;
        Event e;
        e.name = parts[0];
        if (!parse_date(parts[1], e.year, e.month, e.day)) continue;
        if (!parse_time(parts[2], e.hour, e.minute)) continue;
        events.push_back(e);
    }
    return events;
}

bool save_events(const string &username, const vector<Event>& events) {
    string fn = events_filename_for(username);
    ofstream f(fn, ios::trunc);
    if (!f) return false;
    for (auto &e : events) {
        char buf[64];
        snprintf(buf, sizeof(buf), "%04d-%02d-%02d", e.year, e.month, e.day);
        char tbuf[16];
        snprintf(tbuf, sizeof(tbuf), "%02d:%02d", e.hour, e.minute);
        f << e.name << "|" << buf << "|" << tbuf << "\n";
    }
    return true;
}

void show_event(const Event &e, int index = -1) {
    if (index >= 0) cout << "[" << index << "] ";
    cout << e.name << " - ";
    cout << setfill('0') << setw(4) << e.year << "-" << setw(2) << e.month << "-" << setw(2) << e.day;
    cout << " " << setw(2) << e.hour << ":" << setw(2) << e.minute << "\n";
}

///// Core features /////

void add_event_interactive(vector<Event>& events) {
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cout << "Nombre del evento: ";
    string name;
    getline(cin, name);
    trim(name);
    if (name.empty()) {
        cout << "Nombre vacio. Cancelado.\n";
        return;
    }
    cout << "Fecha (YYYY-MM-DD): ";
    string date_str;
    getline(cin, date_str);
    trim(date_str);
    int y,m,d;
    if (!parse_date(date_str, y, m, d)) {
        cout << "Fecha invalida.\n";
        return;
    }
    cout << "Hora (HH:MM): ";
    string time_str;
    getline(cin, time_str);
    trim(time_str);
    int hh,mm;
    if (!parse_time(time_str, hh, mm)) {
        cout << "Hora invalida.\n";
        return;
    }
    Event e{ name, y, m, d, hh, mm };
    events.push_back(e);
    sort(events.begin(), events.end(), [](const Event &a, const Event &b){
        return to_time_t_date(a) < to_time_t_date(b);
    });
    cout << "Evento agregado.\n";
}

void delete_event_interactive(vector<Event>& events) {
    if (events.empty()) {
        cout << "No hay eventos para eliminar.\n";
        return;
    }
    cout << "Lista de eventos:\n";
    for (size_t i = 0; i < events.size(); ++i) {
        show_event(events[i], (int)i);
    }
    cout << "Ingrese el indice del evento a eliminar: ";
    int idx;
    if (!(cin >> idx)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Entrada invalida.\n";
        return;
    }
    if (idx < 0 || static_cast<size_t>(idx) >= events.size()) {
        cout << "Indice fuera de rango.\n";
        return;
    }
    cout << "Eliminando: ";
    show_event(events[idx]);
    events.erase(events.begin() + idx);
    cout << "Evento eliminado.\n";
}

void consult_events_interactive(const vector<Event>& events) {
    if (events.empty()) {
        cout << "No hay eventos registrados.\n";
        return;
    }
    cout << "Rango de dias para consultar un evento (entre 1 y 30): ";
    int days;
    if (!(cin >> days)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Entrada invlaida.\n";
        return;
    }
    if (days < 1 || days > 30) {
        cout << "Rango invalido. Debe ser entre 1 y 30.\n";
        return;
    }
    time_t today0 = today_midnight_time_t();
    time_t upper = today0 + (time_t)days * 24 * 60 * 60 + (24*60*60 - 1); // inclusive end of day
    bool any = false;
    cout << "Eventos en los proximos " << days << " dia(s):\n";
    for (size_t i = 0; i < events.size(); ++i) {
        time_t t = to_time_t_date(events[i]);
        if (t >= today0 && t <= upper) {
            show_event(events[i], (int)i);
            any = true;
        }
    }
    if (!any) cout << "No hay eventos en ese rango.\n";
}

void alert_events_today(const vector<Event>& events) {
    time_t today0 = today_midnight_time_t();
    time_t todayEnd = today0 + (24*60*60 - 1);
    bool any = false;
    for (const auto &e : events) {
        time_t t = to_time_t_date(e);
        if (t >= today0 && t <= todayEnd) {
            if (!any) {
                cout << "----- ALERTA: Eventos para hoy -----\n";
            }
            show_event(e);
            any = true;
        }
    }
    if (any) {
        cout << "------------------------------------\n";
    } else {
        cout << "No hay eventos para hoy.\n";
    }
}

///// Main menu loop /////

void user_menu(const string &username) {
    vector<Event> events = load_events(username);
    cout << "\nBienvenido a Schedule, " << username << "!\n";
    // Al ingresar, mostrar alerta si hay evento hoy
    alert_events_today(events);

    while (true) {
        cout << "\n--- Menu ---\n";
        cout << "1) Agregar evento\n";
        cout << "2) Eliminar evento\n";
        cout << "3) Consultar eventos por rango de dias (1..30)\n";
        cout << "4) Listar todos los eventos\n";
        cout << "5) Guardar y salir\n";
        cout << "6) Salir sin guardar\n";
        cout << "Elija una opcion: ";
        int opt;
        if (!(cin >> opt)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Entrada invalida.\n";
            continue;
        }
        switch (opt) {
            case 1:
                add_event_interactive(events);
                break;
            case 2:
                delete_event_interactive(events);
                break;
            case 3:
                consult_events_interactive(events);
                break;
            case 4:
                if (events.empty()) {
                    cout << "No hay eventos registrados.\n";
                } else {
                    cout << "Todos los eventos:\n";
                    for (size_t i = 0; i < events.size(); ++i) show_event(events[i], (int)i);
                }
                break;
            case 5:
                if (save_events(username, events)) {
                    cout << "Eventos guardados en " << events_filename_for(username) << ". Saliendo...\n";
                } else {
                    cout << "Error al guardar eventos.\n";
                }
                return;
            case 6:
                cout << "Saliendo sin guardar...\n";
                return;
            default:
                cout << "Opción no válida.\n";
                break;
        }
    }
}

int main() {
    cout << "Bienvenido a Schedule\n";
    if (!ensure_users_db()) {
        cerr << "No se pudo inicializar la base de datos de usuarios.\n";
        return 1;
    }

    while (true) {
        cout << "\nSeleccione: \n1) Acceder (login)\n2) Registrarse\n3) Salir\nOpcion: ";
        int opt;
        if (!(cin >> opt)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Entrada invalida.\n";
            continue;
        }
        if (opt == 1) {
            string user, pass;
            cout << "Usuario: ";
            cin >> user;
            cout << "Clave: ";
            cin >> pass;
            if (login_user(user, pass)) {
                user_menu(user);
            } else {
                cout << "Usuario o clave incorrectos.\n";
            }
        } else if (opt == 2) {
            string user, pass;
            cout << "Elija nombre de usuario: ";
            cin >> user;
            if (user.empty()) { cout << "Usuario no valido.\n"; continue; }
            if (username_exists(user)) {
                cout << "El usuario ya existe. Elija otro.\n";
                continue;
            }
            cout << "Elija su clave: ";
            cin >> pass;
            if (register_user(user, pass)) {
                cout << "Registro exitoso. Ahora puede acceder.\n";
            } else {
                cout << "Error registrando usuario.\n";
            }
        } else if (opt == 3) {
            cout << "Saliendo. ¡Hasta luego!\n";
            break;
        } else {
            cout << "Opcion invalida.\n";
        }
    }

    return 0;
}
