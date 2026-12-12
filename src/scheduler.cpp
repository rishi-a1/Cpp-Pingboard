#include "scheduler.h"

#include <thread>
#include <unistd.h>

Scheduler::Scheduler(MonitorManager& mm, Store& st, AlertEngine& ae)
    : mm(mm), st(st), ae(ae), paused(false), started(false) {}

// runs one check, saves the result and raises alerts if needed
void Scheduler::checkMonitor(Monitor& m) {
    std::unique_ptr<Check> check = Check::create(m.getCheckType());
    CheckResult r = check->run(m);
    m.recordCheck(r);
    st.logCheck(m, r);

    std::vector<Alert> alerts = ae.evaluate(m, r);
    for (int i = 0; i < (int)alerts.size(); i++) {
        ae.notify(alerts[i]);
        st.logAlert(alerts[i]);
    }
}

// starts a background thread that runs forever and checks whichever monitors are due
// - sometimes results in 404 when a website has deep bot protection but the time limit
// can usually be adjusted to make up for that
void Scheduler::start() {
    if (started) return;
    std::thread t([this]() {
        while (true) {
            mm.lock();
            if (!paused) {
                bool checkedAny = false;
                for (int i = 0; i < mm.size(); i++) {
                    if (mm.get(i).isDue()) {
                        checkMonitor(mm.get(i));
                        checkedAny = true;
                    }
                }
                if (checkedAny) st.save(mm);
            }
            mm.unlock();
            sleep(1);
        }
    });
    t.detach();
    started = true;
}

void Scheduler::togglePause() {
    mm.lock();
    paused = !paused;
    mm.unlock();
}

bool Scheduler::isPaused() { return paused; }
