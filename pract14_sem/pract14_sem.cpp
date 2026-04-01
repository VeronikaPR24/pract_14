// pract14_sem.cpp : Этот файл содержит функцию "main". Здесь начинается и заканчивается выполнение программы.
//
#include <conio.h>
#include <iostream>
#include <Windows.h>
#include <string>
#define MAX_CLIENTS 20
#define CLUB_CAPACITY 4

using namespace std;

struct ClientRecord {
	DWORD threadID;
	DWORD arriveTick;      //прмход посетителя
	DWORD startTick;
	DWORD endTick;
	BOOL served;		//был ли обслужен
	BOOL timeout;		//ушел ли по таймауту
};

struct ClientInfo
{
	ClientRecord Info;
	std::string Name;
};

struct ClubState {
	ClientInfo clienst[MAX_CLIENTS];
	LONG currentVisitors;
	LONG maxVisitors;
	LONG servedCount;
	LONG timeoutCount;
};

ClubState club;
HANDLE semaph;
HANDLE clientsThread[MAX_CLIENTS];
CRITICAL_SECTION crit_s;
BOOL finish = false;
double sr_timeoutClient = 0;
double sr_servedClient = 0;
double totalServedClient = 0;
int variant = 1;

DWORD WINAPI Nablud(LPVOID lpParam) {
	while (!finish) {
		Sleep(500);
		EnterCriticalSection(&crit_s);
		cout << "\n    Сейчас" << endl;
		cout << "Занято мест: " << club.currentVisitors << endl;
		cout << "Обслужено: " << club.servedCount << endl;
		cout << "Ушло: " << club.timeoutCount << "\n" << endl;
		LeaveCriticalSection(&crit_s);
	}

	return 0;
}

DWORD WINAPI Client(LPVOID lpParam) {
	DWORD wait;
	int index = (int)lpParam;
	DWORD idThread = GetCurrentThreadId();
	DWORD time = GetTickCount();
	EnterCriticalSection(&crit_s);
	club.clienst[index].Info.threadID = idThread;
	club.clienst[index].Info.arriveTick = time;
	club.clienst[index].Info.served = FALSE;
	club.clienst[index].Info.timeout = FALSE;
	club.clienst[index].Name = "Клиент " + std::to_string(index + 1);
	cout << club.clienst[index].Name << " пришел" << endl;
	LeaveCriticalSection(&crit_s);

	if (variant == 1) {
		wait = WaitForSingleObject(semaph, 3000);
	}
	else {
		wait = WAIT_OBJECT_0;
	}

	if (wait == WAIT_OBJECT_0) {
		DWORD start = GetTickCount();
		int work = 2000 + rand() % 3001;
		EnterCriticalSection(&crit_s);
		club.clienst[index].Info.startTick = start;
		club.clienst[index].Info.served = TRUE;
		club.currentVisitors++;
		DWORD timeoutCl = start - club.clienst[index].Info.arriveTick;
		sr_timeoutClient += timeoutCl;

		if (club.currentVisitors > club.maxVisitors){
			club.maxVisitors = club.currentVisitors;
		}

		cout << "Занял рабочее место " << club.clienst[index].Name << endl;
		LeaveCriticalSection(&crit_s);
		Sleep(work);
		EnterCriticalSection(&crit_s);
		DWORD servedCl = club.clienst[index].Info.endTick - start;
		sr_servedClient += servedCl;
		totalServedClient++;
		club.currentVisitors--;
		club.servedCount++;
		club.clienst[index].Info.endTick = GetTickCount();
		cout << "Завершил работу " << club.clienst[index].Name << endl;
		LeaveCriticalSection(&crit_s);

		if(variant == 1)
			ReleaseSemaphore(semaph, 1, NULL);
	}
	else {
		EnterCriticalSection(&crit_s);
		club.clienst[index].Info.timeout = TRUE;
		club.timeoutCount++;
		cout << "Ушел, увы! " << club.clienst[index].Name << endl;
		LeaveCriticalSection(&crit_s);
	}
	
	return 0;
}

int main()
{
	setlocale(0, "rus");
	cout << "С семафором - 1, без - 2" << endl;
	cin >> variant;
	HANDLE hClientThread[MAX_CLIENTS];
	HANDLE hNablud;
	InitializeCriticalSection(&crit_s);

	if (variant == 1) {
		semaph = CreateSemaphore(NULL, CLUB_CAPACITY, CLUB_CAPACITY, NULL);
		if (semaph == NULL) {
			cout << "Ошибка создания семафора" << endl;
			return 1;
		}
	}

	hNablud = CreateThread(NULL, 0, Nablud, NULL, 0, NULL);
	SetThreadPriority(hNablud, THREAD_PRIORITY_LOWEST);

	for (int i = 0; i < MAX_CLIENTS; i++) {
		hClientThread[i] = CreateThread(NULL, 0, Client, (LPVOID)i, 0, NULL);
		Sleep(20);
		if (i < 8)
			SetThreadPriority(hClientThread[i], THREAD_PRIORITY_NORMAL);
		else if(i < 16)
			SetThreadPriority(hClientThread[i], THREAD_PRIORITY_BELOW_NORMAL);
		else
			SetThreadPriority(hClientThread[i], THREAD_PRIORITY_HIGHEST);
	}

	WaitForMultipleObjects(MAX_CLIENTS, hClientThread, TRUE, INFINITE);
	finish = true;
	WaitForSingleObject(hNablud, INFINITE);

	for (int i = 0; i < MAX_CLIENTS; i++) 
		CloseHandle(hClientThread[i]);

	CloseHandle(hNablud);

	if (variant == 1) {
		CloseHandle(semaph);
	}

	DeleteCriticalSection(&crit_s);
	
	double finish_srTC = sr_timeoutClient / totalServedClient;
	double finish_srSC = sr_servedClient / totalServedClient;
	cout << "среднее время ожидания " << finish_srTC << endl;
	cout << "среднее время обслуживания " << finish_srSC << endl;
	return 0;
}
