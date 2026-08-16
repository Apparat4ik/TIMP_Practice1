#include <iostream>
#include <vector>
#include <string>
#include <memory>
#include <stdexcept>

using namespace std;

// --- Сущности ---

struct Employee {
    int id;
    string fullName;
    string position;
    bool safetyTrainingPassed;
};

struct Equipment {
    int id;
    string name;
    string workshopLocation;
};

struct Incident {
    int id;
    int employeeId;
    int equipmentId;
    string description;
    string severity;
};


// --- Слой доступа к данным ---

// Репозиторий сотрудников
class IEmployeeRepository {
 public:
    virtual Employee getById(int id) = 0;
};

class MockEmployeeRepository : public IEmployeeRepository {
 private:
    vector<Employee> db = {
        {1, "Иванов И.И.", "Токарь", true},
        {2, "Петров П.П.", "Фрезеровщик", false} // Не прошел ТБ
    };
 public:
    Employee getById(int id) override {
        for (const auto& emp : db) {
            if (emp.id == id) return emp;
        }
        throw invalid_argument("Сотрудник не найден");
    }
};

// Репозиторий оборудования
class IEquipmentRepository {
 public:
    virtual Equipment getById(int id) = 0;
};

class MockEquipmentRepository : public IEquipmentRepository {
 private:
    vector<Equipment> db = {
        {101, "Станок ЧПУ-1", "Цех А"},
        {102, "Пресс гидравлический", "Цех Б"}
    };
 public:
    Equipment getById(int id) override {
        for (const auto& eq : db) {
            if (eq.id == id) return eq;
        }
        throw invalid_argument("Оборудование не найдено");
    }
};

// Репозиторий инцидентов
class IIncidentRepository {
 public:
    virtual void save(const Incident& incident) = 0;
    virtual vector<Incident> findAll() = 0;
};

class MockIncidentRepository : public IIncidentRepository {
 private:
    vector<Incident> db;
    int nextId = 1;
 public:
    void save(const Incident& incident) override {
        Incident newInc = incident;
        newInc.id = nextId++;
        db.push_back(newInc);
    }
    vector<Incident> findAll() override { return db; }
};


// --- Слой бизнес-логики ---

// Модуль оповещения
class NotificationService {
 public:
    void sendCriticalAlert(const string& message) {
        // Эмуляция отправки Email/SMS
        cout << "\n[!!! СИСТЕМНОЕ ОПОВЕЩЕНИЕ !!!] " << message << "\n";
    }
};

// Модуль управления персоналом и допусками
class PersonnelService {
 private:
    shared_ptr<IEmployeeRepository> repo;
 public:
    PersonnelService(shared_ptr<IEmployeeRepository> r) : repo(r) {}
    
    bool validateEmployeeAccess(int empId) {
        Employee emp = repo->getById(empId);
        return emp.safetyTrainingPassed;
    }
};

// Модуль мониторинга оборудования
class EquipmentService {
 private:
    shared_ptr<IEquipmentRepository> repo;
 public:
    EquipmentService(shared_ptr<IEquipmentRepository> r) : repo(r) {}
    
    bool validateEquipmentExists(int eqId) {
        repo->getById(eqId); // Выбросит исключение, если нет
        return true;
    }
};

// Модуль управление инцидентами
class IncidentService {
 private:
    shared_ptr<IIncidentRepository> incidentRepo;
    shared_ptr<PersonnelService> personnelSvc;
    shared_ptr<EquipmentService> equipmentSvc;
    shared_ptr<NotificationService> notifSvc;

 public:
    IncidentService(
        shared_ptr<IIncidentRepository> iRepo,
        shared_ptr<PersonnelService> pSvc,
        shared_ptr<EquipmentService> eSvc,
        shared_ptr<NotificationService> nSvc
    ) : incidentRepo(iRepo), personnelSvc(pSvc), equipmentSvc(eSvc), notifSvc(nSvc) {}

    void registerIncident(int empId, int eqId, const string& desc, const string& severity) {
        // 1. Делегирование проверок смежным модулям
        if (!personnelSvc->validateEmployeeAccess(empId)) {
            throw runtime_error("У сотрудника нет допуска по ТБ! Инцидент критичен.");
        }
        equipmentSvc->validateEquipmentExists(eqId);

        // 2. Валидация собственных бизнес-правил
        if (severity != "Низкий" && severity != "Средний" && severity != "Высокий") {
            throw invalid_argument("Неверный уровень угрозы.");
        }

        // 3. Сохранение
        Incident inc = {0, empId, eqId, desc, severity};
        incidentRepo->save(inc);

        // 4. Взаимодействие с модулем оповещений
        if (severity == "Высокий") {
            notifSvc->sendCriticalAlert("Зарегистрирована угроза ВЫСОКОГО уровня на оборудовании ID:" + to_string(eqId));
        }
    }

    vector<Incident> getAll() { return incidentRepo->findAll(); }
};


// --- Слой представления ---

// Модуль UI
class ConsoleUI {
 private:
    shared_ptr<IncidentService> incidentSvc;
 public:
    ConsoleUI(shared_ptr<IncidentService> iSvc) : incidentSvc(iSvc) {}

    void run() {
        int choice;
        while (choice != 0) {
            cout << "\n=== ПромБезопасность: Панель управления ===\n";
            cout << "1. Зафиксировать нарушение (ID сотр. 1-2, ID оборуд. 101-102)\n";
            cout << "2. Журнал инцидентов\n";
            cout << "0. Выход\n";
            cout << "Выбор: ";
            

            cin >> choice;
            switch (choice) {
                case 1: {
                    int empId, eqId;
                    string desc, sev;
                    
                    cout << "ID Сотрудника: "; cin >> empId;
                    cout << "ID Оборудования: "; cin >> eqId;
                    cout << "Описание: "; cin.ignore(); getline(cin, desc);
                    cout << "Угроза (Низкий/Средний/Высокий): "; getline(cin, sev);

                    try {
                        incidentSvc->registerIncident(empId, eqId, desc, sev);
                        cout << "[УСПЕХ] Запись добавлена в базу данных.\n";
                    } catch (const exception& e) {
                        cout << "[ОШИБКА БИЗНЕС-ЛОГИКИ] " << e.what() << "\n";
                    }
                    break;
                }
                
                case 2: {
                    auto list = incidentSvc->getAll();
                    cout << "\n--- Журнал ---\n";
                    if (list.empty()) cout << "Пусто.\n";
                    for (const auto& i : list) {
                        cout << "Сотрудник ID:" << i.employeeId 
                                << " | Оборудование ID:" << i.equipmentId 
                                << " | [" << i.severity << "] " << i.description << "\n";
                    }
                    break;
                }
            }
        };
    }
};


int main() {
    setlocale(LC_ALL, "Russian");

    // Инициализация слоя данных
    auto empRepo = make_shared<MockEmployeeRepository>();
    auto eqRepo = make_shared<MockEquipmentRepository>();
    auto incRepo = make_shared<MockIncidentRepository>();

    // Инициализация модулей бизнес-логики
    auto notifSvc = make_shared<NotificationService>();
    auto persSvc = make_shared<PersonnelService>(empRepo);
    auto equipSvc = make_shared<EquipmentService>(eqRepo);
    
    auto incSvc = make_shared<IncidentService>(incRepo, persSvc, equipSvc, notifSvc);
    ConsoleUI ui(incSvc);
    ui.run();

    return 0;
}
