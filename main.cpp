#include <iostream>
#include <list>
#include <functional>
#include <map>
#include <string>
#include <stdexcept>
using namespace std;
using Command = function<void(const list<string>&)>;
class Entity {
    double x, y, vida, nivel;
    string nombre, recursos;
public:
    Entity(): x(0), y(0), vida(0), nivel(0), nombre("Sin nombre"), recursos("Ningun recurso") {}
    void heal(double vida_) {
        vida += vida_;
    }
    void damage(double danho_) {
        vida -= danho_;
    }
    void move(double x_, double y_) {
        x += x_;
        y += y_;
    }
    string snapshot() const {
        return "Posicion: (" + std::to_string(x) +
               ", " + std::to_string(y) +
               "), vida: " + std::to_string(vida) +
               ", nivel: " + std::to_string(nivel) +
               ", nombre: " + nombre +
               ", recursos: " + recursos;
    }
};
void FLheal(Entity& entity, const list<string>& args) {
    if (args.size() != 1) throw invalid_argument("Error: cantidad incorrecta de argumentos");;
    try {
        double vida = stod(args.front());
        entity.heal(vida);
    } catch (...) {
        cout << "Error: Se requieren argumentos numericos\n";
        return;
    }
}
class CommandCenter {
    Entity& entity;
    map<string,Command> comandos;
    list<string> historial;
    map<string, list<pair<string, list<string>>>> macros;
public:
    CommandCenter(Entity& entity_) : entity(entity_) {}
    void registerCommand(const string& nombre, Command comando) {
        comandos[nombre] = comando;
    }
    void execute(const string& nombre,const list<string>& argumento) {
        if (argumento.size() > 2) throw invalid_argument("Error: cantidad incorrecta de argumentos");
        if (comandos.find(nombre) == comandos.end()) {
            historial.push_back("Error: comando inexistente");
            return;
        }
        string historia = "Antes: " + entity.snapshot();
        comandos[nombre](argumento);
        historia += " | despues: " + entity.snapshot();
        historial.push_back(historia);
    }
    void eliminateCommand(const string& nombre) {
        auto it = comandos.find(nombre);
        if (it == comandos.end()) {
            historial.push_back("Error: comando " + nombre + " es inexistente");
            return;
        }
        comandos.erase(it);
        historial.push_back("Se elimino el comando" + nombre);
    }
    void registerMacro(const string& name, const list<pair<string, list<string>>>& step) {
        macros[name] = step;
    };
    void executeMacro(const string& name) {
        auto itM = macros.find(name);
        if (itM == macros.end()) return;
        auto it = itM->second.begin();
        while (it != itM->second.end()) {
            execute(it->first, it->second);
            ++it;
        }
    };
};
class coordenadas {
    Entity& entity;
    size_t contador;
    list<string> historial;
public:
    coordenadas(Entity& entity_) : entity(entity_), contador(0){}
    void operator()(const list<string>& args){
        if (args.size() != 2) throw invalid_argument("Error: cantidad incorrecta de argumentos");
        try {
            if (contador>=3) return;
            auto it = args.begin();
            double x_ = std::stod(*it);
            ++it;
            double y_ = std::stod(*it);
            string historia = "Antes: " + entity.snapshot();
            entity.move(x_, y_);
            historia += " | despues: " + entity.snapshot();
            historial.push_back(historia);
            contador++;
        } catch (...) {
            cout << "Error: Se requieren argumentos numericos\n";
            return;
            }
    }
};
int main() {
    Entity entity;
    CommandCenter center(entity);
    list<string>args;
    //Funcion libre:
    args.push_back("7");
    center.registerCommand("heal",
        bind(FLheal, ref(entity), placeholders::_1)) ;
    center.execute("heal", args) ;
    //Expresion lambda:
    list<string>args2;
    args2.push_back("6");
    center.registerCommand("damage", [&](const list<string>& argsDmg) {
        if (argsDmg.size() != 1) throw invalid_argument("Error: cantidad incorrecta de argumentos");;
        try {
            entity.damage(stod(argsDmg.front()));
        } catch (...) {
            cout << "Error: Se requieren argumentos numericos\n";
            return;
        }
    });
    //Functor:
    list<string>args3;
    args3.push_back("5");
    args3.push_back("5");
    center.registerCommand("move",coordenadas(entity));
    center.execute("move", args3);
    //Sin argumentos:
    list<string> vacio;
    center.registerCommand("status", [&](const list<string>& argsStatus) {
        if (!argsStatus.empty()) return;
        cout << entity.snapshot() << endl;
    });
    center.execute("status", vacio);
    //MACROS:
    center.registerMacro("Heal and move", {
        {"heal", {"8"}},
        {"move", {"9", "9"}}
    });
    center.executeMacro("Heal and move");
    center.registerMacro("Damage and status", {
        {"damage", {"6"}},
        {"status", {}}
    });
    center.executeMacro("Damage and status");
    center.registerMacro("Heal, move and status", {
        {"heal", {"4"}},
        {"move", {"2", "3"}},
        {"status", {}}
    });
    /* NO COMPILA:
    list<string> malo;
    malo.push_back("hola");
    center.execute("heal", malo);
    ---------
    list<string> demasiados = {"1", "2", "3"};
    center.execute("heal", demasiados);
    ----------
    center.execute("comandoFantasma", vacio);
     */
    center.executeMacro("Heal, move and status");
    center.eliminateCommand("status");
    center.eliminateCommand("damage");
    center.eliminateCommand("heal");
    center.eliminateCommand("move");
    cout << "Estado final: " << entity.snapshot() << endl;
}