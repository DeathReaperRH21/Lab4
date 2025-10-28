#include <getopt.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <signal.h>
#include <unistd.h>
#include <stdio.h>
#include <time.h>
#include <string>
#include "StepList.h"
#define TIMER_SIGNAL (SIGRTMIN + 2)
using namespace std;

StepList* recipeSteps;
vector<int>* completedSteps;
int completeCount = 0;

void PrintHelp() // Given
{

	cout << "Usage: ./MasterChef -i <file>\n\n";
	cout<<"--------------------------------------------------------------------------\n";
	cout<<"<file>:    "<<"csv file with Step, Dependencies, Time (m), Description\n";
	cout<<"--------------------------------------------------------------------------\n";
	exit(1);
}

string ProcessArgs(int argc, char** argv) // Given
{
	string result = "";
	// print help if odd number of args are provided
	if (argc < 3) {
		PrintHelp();
	}

	while (true)
	{
		const auto opt = getopt(argc, argv, "i:h");

		if (-1 == opt)
			break;

		switch (opt)
		{
		case 'i':
			result = std::string(optarg);
			break;
		case 'h': // -h or --help
		default:
			PrintHelp();
			break;
		}
	}

	return result;
}

// Creates and starts a timer given a pointer to the step to start and when it will expire in seconds.
void makeTimer( Step *timerID, int expire) // Given
{
    struct sigevent te;
    struct itimerspec its;

    /* Set and enable alarm */
    te.sigev_notify = SIGEV_SIGNAL;
    te.sigev_signo = SIGRTMIN;
    te.sigev_value.sival_ptr = timerID;
    timer_create(CLOCK_REALTIME, &te, &(timerID->t_id));
    if (timer_create(CLOCK_REALTIME, &te, &(timerID->t_id)) == -1) {
        perror("timer_create");
    }
    its.it_interval.tv_sec = 0;
    its.it_interval.tv_nsec = 0;
    its.it_value.tv_sec = expire;
    its.it_value.tv_nsec = 0;
    timer_settime(timerID->t_id, 0, &its, NULL);
}

// Triggers when the time for the step has elapsed.
// the siginfo_t* pointer holds the step information in the si_value.sival_ptr
// You will need to print out that the step has completed
// Mark the step to be removed as a dependency, and trigger the remove dep handler.
// TO COMPLETE Section 2
static void timerHandler( int sig, siginfo_t *si, void *uc )
{
	// Retrieve timer pointer from the si->si_value
    Step* comp_item = (Step*)si->si_value.sival_ptr;

	/* TODO This Section - 2 */
	// Officially complete the step using completedSteps and completeCount
	// Ready to remove that dependency, call the trigger for the appropriate handler
	/* End Section - 2 */
	// Mark step as completed
	comp_item->PrintComplete();
	completedSteps->push_back(comp_item->id);
	completeCount++;
	// Trigger the dependency removal handler
	raise(SIGUSR1);
	ofstream trace("trace.txt", ios::app);
	trace << "Timer expired for step " << comp_item->id << endl;
	trace.close();
}

// Removes the copmleted steps from the dependency list of the step list.
// Utilize the completedSteps vector and the RemoveDependency method.
// To Complete - Section 3
void RemoveDepHandler(int sig) {
	/* TODO This Section - 3 */
	// Foreach step that has been completed since last run, remove it as a dependency
	/* End Section - 3 */
	for (size_t i = 0; i < completedSteps->size(); ++i) {
		int stepNum = completedSteps->at(i);
		recipeSteps->RemoveDependency(stepNum);
}
	ofstream trace("trace.txt", ios::app);
	trace << "SIGUSR1 received. Removing dependencies." << endl;
	trace.close();

	// Clear completed steps after processing
	completedSteps->clear();

}

// Associate the signals to the signal handlers as appropriate
// Continuously check what steps are ready to be run, and start timers for them with makeTimer()
// run until all steps are done.
// To Complete - Section 1
int main(int argc, char **argv)
{
	string input_file = ProcessArgs(argc, argv);
	if(input_file.empty()) {
		exit(1);
	}
	
	// Initialize global variables
	completedSteps = new vector<int>();
	recipeSteps = new StepList(input_file);

	sigset_t mask;
	sigemptyset(&mask);
	sigaddset(&mask, TIMER_SIGNAL);
	sigprocmask(SIG_UNBLOCK, &mask, NULL);

    /* Set up signal handler. */
	struct sigaction sa;
	sa.sa_flags = SA_SIGINFO;
	sa.sa_sigaction = timerHandler;
	sigemptyset(&sa.sa_mask);
	sigaction(SIGRTMIN + 2, &sa, NULL);

	/* TODO This Section - 1 */
	// Associate the signal SIGRTMIN with the sa using the sigaction function
	// Associate the appropriate handler with the SIGUSR1 signal, for removing dependencies
	if (sigaction(SIGRTMIN, &sa, NULL) == -1) {
		perror("sigaction");
		exit(EXIT_FAILURE);
	}

// Associate SIGUSR1 with RemoveDepHandler using signal()
	signal(SIGUSR1, RemoveDepHandler);
	// Until all steps have been completed, check if steps are ready to be run and create a timer for them if so
	/* End Section - 1 */
	while (completeCount < recipeSteps->Count()) {
		vector<Step*> readySteps = recipeSteps->GetReadySteps();
		for (Step* step : readySteps) {
			if (!step->running) {
				step->running = true; 
				//cout << "Starting step " << step->id << ": " << step->description << endl;
				// cerr << "DEBUG: completeCount = " << completeCount << endl;
				// cerr << "DEBUG: Starting timer for step " << step->id << endl;
				makeTimer(step, step->duration);    	
	}

			}
		}

		sleep(1); // avoid busy waiting
	cout << "Enjoy!" << endl;
}