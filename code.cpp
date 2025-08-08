#include <iostream>
#include <vector>
#include <map>
#include <set>
#include <iomanip>
#include <ctime>
#ifdef _WIN32
#define CLEAR "CLS"
#else
#define CLEAR "clear"
#endif
using namespace std;

struct Task {
    int id;
    string name;
    int priority;
    int duration; // in days
    string startDate;
    string endDate;
    vector<int> dependencies;
    bool isDone;

    Task(int id, string name, int priority, int duration, string startDate, string endDate, vector<int> deps)
        : id(id), name(name), priority(priority), duration(duration), startDate(startDate), endDate(endDate), dependencies(deps), isDone(false) {}
};

class TaskManager {
private:
    vector<Task> tasks;
    map<int, int> idToIndex;

    void rebuildIndexMap() {
        idToIndex.clear();
        for (size_t i = 0; i < tasks.size(); ++i)
            idToIndex[tasks[i].id] = static_cast<int>(i);
    }

    bool dependenciesDone(const Task &task, const set<int> &selected) {
        for (int dep : task.dependencies)
            if (selected.find(dep) == selected.end())
                return false;
        return true;
    }

    bool isEndDateOver(const string &endDate) {
        int y, m, d;
        if (sscanf(endDate.c_str(), "%d-%d-%d", &y, &m, &d) != 3)
            return false;

        time_t now = time(0);
        tm *ltm = localtime(&now);

        int cy = 1900 + ltm->tm_year;
        int cm = 1 + ltm->tm_mon;
        int cd = ltm->tm_mday;

        if (y < cy) return true;
        if (y == cy && m < cm) return true;
        if (y == cy && m == cm && d < cd) return true;
        return false;
    }

public:
    void addTask() {
        system(CLEAR);
        int id, priority, duration, depCount;
        string name, startDate, endDate;
        vector<int> deps;

        cout << "========== ADD TASK #" << tasks.size() + 1 << " ==========\n";
        cout << "Enter Task ID         : ";
        cin >> id;

        if (idToIndex.count(id)) {
            cout << "❌ Task ID already exists.\n";
            return;
        }

        cin.ignore();
        cout << "Enter Task Name       : ";
        getline(cin, name);
        cout << "Enter Priority (1-10) : ";
        cin >> priority;
        cout << "Enter Duration (days) : ";
        cin >> duration;
        cin.ignore();
        cout << "Enter Start Date (YYYY-MM-DD): ";
        getline(cin, startDate);
        cout << "Enter End Date (YYYY-MM-DD)  : ";
        getline(cin, endDate);

        cout << "Enter #Dependencies   : ";
        cin >> depCount;

        deps.resize(depCount);
        for (int i = 0; i < depCount; ++i) {
            cout << "  Dependency ID " << i + 1 << ": ";
            cin >> deps[i];
        }

        tasks.emplace_back(id, name, priority, duration, startDate, endDate, deps);
        rebuildIndexMap();
        cout << "\n✅ Task added successfully!\n\n";
    }

    void markTaskAsDone() {
        system(CLEAR);
        int id;
        cout << "========== MARK TASK AS DONE ==========\n";
        cout << "Enter Task ID to mark as done: ";
        cin >> id;

        if (idToIndex.count(id)) {
            tasks[idToIndex[id]].isDone = true;
            cout << "✅ Task " << id << " marked as done.\n";
        } else {
            cout << "❌ Task not found.\n";
        }

        showProgress();
    }

    void deleteTask() {
        system(CLEAR);
        int id;
        cout << "========== DELETE TASK ==========\n";
        cout << "Enter Task ID to delete: ";
        cin >> id;

        if (!idToIndex.count(id)) {
            cout << "❌ Task not found.\n";
            return;
        }

        int index = idToIndex[id];
        tasks.erase(tasks.begin() + index);
        rebuildIndexMap();
        cout << "🗑 Task " << id << " deleted successfully.\n";
    }

    void showProgress() {
        int total = tasks.size(), completed = 0;
        for (const auto &task : tasks)
            if (task.isDone)
                completed++;

        int percent = (total == 0 ? 0 : (completed * 100) / total);
        cout << "\n📊 Progress: " << percent << "% (" << completed << "/" << total << " tasks)\n";
    }

    void showAllTasks() {
        system(CLEAR);
        cout << "========== 📋 ALL TASKS ==========\n\n";
        if (tasks.empty()) {
            cout << "No tasks added yet.\n";
            return;
        }

        printf("%-5s %-20s %-10s %-10s %-12s %-12s %-15s %-10s\n", "ID", "Name", "Priority", "Days", "Start Date", "End Date", "Deadline Status", "Status");
        cout << string(95, '-') << "\n";
        for (const auto &task : tasks) {
            string deadlineStatus = isEndDateOver(task.endDate) ? "⏰ Overdue" : "🟢 OK";
            printf("%-5d %-20s %-10d %-10d %-12s %-12s %-15s %-10s\n",
                   task.id, task.name.c_str(), task.priority, task.duration,
                   task.startDate.c_str(), task.endDate.c_str(),
                   deadlineStatus.c_str(),
                   task.isDone ? "✅ Done" : "❌ Pending");
        }
    }

    void mergeSortByPriority(size_t l, size_t r) {
        if (l >= r) return;
        size_t m = (l + r) / 2;
        mergeSortByPriority(l, m);
        mergeSortByPriority(m + 1, r);

        vector<Task> merged;
        size_t i = l, j = m + 1;
        while (i <= m && j <= r)
            merged.push_back((tasks[i].priority > tasks[j].priority) ? tasks[i++] : tasks[j++]);

        while (i <= m) merged.push_back(tasks[i++]);
        while (j <= r) merged.push_back(tasks[j++]);

        for (size_t k = l; k <= r; ++k)
            tasks[k] = merged[k - l];
    }

    void showSortedByPriority() {
        system(CLEAR);
        if (tasks.empty()) {
            cout << "No tasks available to sort.\n";
            return;
        }

        mergeSortByPriority(0, tasks.size() - 1);
        cout << "========== 🔽 SORTED BY PRIORITY (Merge Sort) ==========\n";
        showAllTasks();
    }

    void showGreedyNextTask() {
        system(CLEAR);
        set<int> done = getDoneIDs();
        double bestRatio = -1;
        Task *best = nullptr;

        for (auto &task : tasks) {
            if (!task.isDone && dependenciesDone(task, done) && task.duration > 0) {
                double ratio = (double)task.priority / task.duration;
                if (ratio > bestRatio) {
                    bestRatio = ratio;
                    best = &task;
                }
            }
        }

        cout << "========== ⚡ GREEDY PICK ==========\n";
        if (best) {
            cout << "Do next: " << best->name << " (ID: " << best->id
                 << ", Priority: " << best->priority
                 << ", Days: " << best->duration
                 << ", Start Date: " << best->startDate
                 << ", End Date: " << best->endDate
                 << ", Ratio: " << bestRatio << ")\n";
        } else {
            cout << "No task can be selected right now (dependency pending or all done).\n";
        }
    }

    set<int> getDoneIDs() {
        set<int> done;
        for (auto &task : tasks)
            if (task.isDone)
                done.insert(task.id);
        return done;
    }

    void recommendBestTaskSet() {
        system(CLEAR);
        if (tasks.empty()) {
            cout << "No tasks available to recommend.\n";
            return;
        }

        int timeLimit;
        cout << "Enter time limit (days): ";
        cin >> timeLimit;

        size_t n = tasks.size();
        vector<pair<int, vector<int>>> dp(1 << n, {-1, {}}); // Reset every call
        dp[0] = {0, {}};

        for (int mask = 0; mask < (1 << n); ++mask) {
            if (dp[mask].first == -1) continue;

            int currentTime = 0;
            set<int> selected;
            for (size_t i = 0; i < n; ++i)
                if (mask & (1 << i)) {
                    currentTime += tasks[i].duration;
                    selected.insert(tasks[i].id);
                }

            if (currentTime > timeLimit) continue;

            for (size_t i = 0; i < n; ++i) {
                if ((mask & (1 << i)) == 0 && !tasks[i].isDone && dependenciesDone(tasks[i], selected)) {
                    int nextMask = mask | (1 << i);
                    int nextPriority = dp[mask].first + tasks[i].priority;
                    if (nextPriority > dp[nextMask].first) {
                        dp[nextMask].first = nextPriority;
                        dp[nextMask].second = dp[mask].second;
                        dp[nextMask].second.push_back(static_cast<int>(i));
                    }
                }
            }
        }

        pair<int, vector<int>> best = {0, {}};
        for (auto &entry : dp)
            if (entry.first > best.first)
                best = entry;

        cout << "========== 🎯 RECOMMENDED TASK SET ==========\n";
        if (best.second.empty()) {
            cout << "❌ No valid task combination within time limit.\n";
            return;
        }

        int totalTime = 0;
        for (int idx : best.second) {
            Task &t = tasks[idx];
            cout << "→ " << t.name << " (ID: " << t.id << ", Priority: " << t.priority
                 << ", Days: " << t.duration << ", Start: " << t.startDate
                 << ", End: " << t.endDate << ")\n";
            totalTime += t.duration;
        }

        cout << "🌟 Total Priority: " << best.first << " | Total Time: " << totalTime << " days\n";
        cout << "✅ Follow this path to get maximum benefit!\n";
    }
};

int main() {
    TaskManager tm;
    int choice;

    while (true) {
        cout << "\n\n========== TASK MANAGER ==========\n";
        cout << "1. Add Task\n";
        cout << "2. Mark Task as Done\n";
        cout << "3. View All Tasks\n";
        cout << "4. View Progress\n";
        cout << "5. Sort Tasks by Priority (Divide & Conquer)\n";
        cout << "6. Suggest Next Task (Greedy)\n";
        cout << "7. Recommend Best Task Set (Dynamic Programming)\n";
        cout << "8. Delete Task\n";
        cout << "9. Exit\n";
        cout << "Enter your choice: ";
        cin >> choice;

        switch (choice) {
        case 1: tm.addTask(); break;
        case 2: tm.markTaskAsDone(); break;
        case 3: tm.showAllTasks(); break;
        case 4: tm.showProgress(); break;
        case 5: tm.showSortedByPriority(); break;
        case 6: tm.showGreedyNextTask(); break;
        case 7: tm.recommendBestTaskSet(); break;
        case 8: tm.deleteTask(); break;
        case 9: cout << "Goodbye!\n"; return 0;
        default: cout << "❌ Invalid choice. Try again.\n";
        }
    }
}
