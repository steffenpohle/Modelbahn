
#ifndef _TURNOUT_H_
#define _TURNOUT_H_

#include <string>

#include "modelbahn.h"
#include "server.h"
//
#define TURNOUT_F_INVERSE 	0x0001	// inverse output
#define TURNOUT_F_ACTIVE 	0x0002	// motor/output active
#define TURNOUT_F_TURNOUT 	0x0004	// turnout active
#define TURNOUT_F_ISRELAIS 	0x0008	// output is relais no auto off
#define TURNOUT_F_ERROR		0x8000  // an error occured

#define TURNOUT_DEFAULT_ACTIVETIMEOUT 250		// active timeout default value

struct s_Turnout {
	char name[REFERENCENAME_LEN];			// reference name
	char ifname[REFERENCENAME_LEN];			// controllername
	int addr;								// address on bus
	int flags;								// setup of some flags;
	int activetimeout;						// time in ms // 0 will be set to DEFAULT
	struct timeval activatetime;			// set both to 0 for inactive

	char lockedby[REFERENCENAME_LEN];				// element locked by locreference (only set by server, not by JSON/Webinterface)
} typedef Turnout;


class Turnouts {
	private:
		Turnout *turnouts;
		int max;
		int changed;

		pthread_mutex_t mtx;
		int Lock();
		int UnLock();

		// not thread safe
		JSONParse _GetJSON(int idx);
	public:
		Turnouts();
		~Turnouts();

		bool IsChanged() { return changed; };
		void ClearChanged() { changed = 0; };

		int Change(Turnout *to);
		int Delete(string name);
		int Set(string name, int active);
		int Get(string name);

		void Loop();

		JSONParse GetJSON(string name);
		void GetJSONAll(JSONParse *json);
		Turnout GetTurnoutFromJSON(JSONParse *j);

		string GetName(int idx);
		int GetIdx(string name);
		int GetFlags(int idx);
		void SetFlags(int idx, int flags);
		int GetFlags(string name);
		void SetFlags(string name, int flags);

		void SetFromBus(string name, int addr, int active);
};

#endif
