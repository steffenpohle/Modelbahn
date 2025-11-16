
#include "modelbahn.h"
#include "turnout.h"

Turnouts::Turnouts() {
	changed = 0;
	turnouts = (Turnout*) malloc(sizeof(Turnout)*TURNOUTS_MAX);
	memset (turnouts, 0x0, sizeof(Turnout)*TURNOUTS_MAX);
	max = TURNOUTS_MAX;
	pthread_mutex_init(&mtx, NULL);
};

Turnouts::~Turnouts() {
	free (turnouts);
	max = 0;
	turnouts = NULL;
};


int Turnouts::Lock() {
	// debug ("");
	if (pthread_mutex_lock(&mtx) == 0) return 1;
	else return 0;
}


int Turnouts::UnLock() {
	// debug ("");
	if (pthread_mutex_unlock(&mtx) == 0) return 1;
	else return 0;
}


JSONParse Turnouts::_GetJSON(int idx) {
	JSONParse json;
	JSONElement je;
	string s = "";

	json.Clear();

	s = turnouts[idx].name; json.AddObject("name", s);
	s = turnouts[idx].ifname; json.AddObject("ifname", s);
	json.AddObject("addr", turnouts[idx].addr);
	json.AddObject("activetimeout", turnouts[idx].activetimeout);
	json.AddObject("flags", turnouts[idx].flags);
	json.AddObject("lockedby", turnouts[idx].lockedby);

	return json;
};


JSONParse Turnouts::GetJSON(string name) {
	int i;
	JSONParse jp;

	jp.Clear();

	Lock();
	for (i = 0; i < max; i++) if (turnouts[i].name[0] != 0) {
		if (name.compare(turnouts[i].name) == 0) {
			jp = _GetJSON(i);
		}
	}

	UnLock();

	return jp;
};


void Turnouts::GetJSONAll(JSONParse *json) {
	int i, cnt;
	JSONElement je;

	Lock();

	//
	// write all railway data
	// create json object array manualy
	je.type = JSON_T_ARRAY;
	je.name = "turnouts";
	for (cnt = 0, i = 0; i < max; i++)
		if (turnouts[i].name[0] != 0) {
			if (cnt != 0) je.value += ",";			// not first element
			je.value += _GetJSON(i).ToString();
			cnt++;
		}
	json->AddObject(je);

	UnLock();
};


Turnout Turnouts::GetTurnoutFromJSON(JSONParse *j) {
	Turnout to;
	string s;

	to.name[0] = 0;
	to.ifname[0] = 0;
	to.addr = 0;
	to.activetimeout = TURNOUT_DEFAULT_ACTIVETIMEOUT;		// default active timeout in MS
	to.flags = 0;

	j->GetValue("name", &s);
	strncpy (to.name, s.c_str(), REFERENCENAME_LEN);
	j->GetValue("ifname", &s);
	strncpy (to.ifname, s.c_str(), REFERENCENAME_LEN);
	j->GetValueInt("addr", &to.addr);
	j->GetValueInt("activetimeout", &to.activetimeout);
	j->GetValueInt("flags", &to.flags);

	return to;
};


int Turnouts::Change(Turnout *to) {
	int i;
	int ifree = -1;

	Lock();

	for (i = 0; i < max; i++) {
		if (turnouts[i].name[0] != 0) {
			// found element
			if (strncmp(turnouts[i].name, to->name, REFERENCENAME_LEN) == 0) {
				ifree = i;
				break;
			}
		}
		else if (ifree == -1) ifree = i;
	}
	// element not found add new element
	if (ifree != -1 && ifree < max) {
		turnouts[ifree] = *to;
		strncpy (turnouts[ifree].name, to->name, REFERENCENAME_LEN);
		strncpy (turnouts[ifree].ifname, to->ifname, REFERENCENAME_LEN);
		turnouts[ifree].activetimeout = to->activetimeout;
	}

	changed = 1;
	UnLock();

	return 1;
};


int Turnouts::Delete(string name) {
	int i;

	Lock();
	for (i = 0; i < max; i++) if (turnouts[i].name[0] != 0) {
		if (name.compare(turnouts[i].name) == 0) {
			turnouts[i].name[0] = 0;
			turnouts[i].ifname[0] = 0;
			turnouts[i].addr = 0;
			turnouts[i].flags = 0;
			turnouts[i].activetimeout = TURNOUT_DEFAULT_ACTIVETIMEOUT;
			changed = 1;
			break;
		}
	}

	UnLock();

	return 1;
};


int Turnouts::Set(string name, int value) {
	int i;
	JSONParse jp;

	debug ("Enter Turnout:%s Value:%d", name.c_str(), value);
	//
	Lock();
	for (i = 0; i < max; i++) if (turnouts[i].name[0] != 0) {
		if (name.compare(turnouts[i].name) == 0) {
			debug ("Name:%s Flags:%d[%c%c%c%c] Value:%d", name.c_str(), turnouts[i].flags,
					(turnouts[i].flags & TURNOUT_F_ISRELAIS) ? 'R' : '-',
					(turnouts[i].flags & TURNOUT_F_TURNOUT) ? 'T' : '-',
					(turnouts[i].flags & TURNOUT_F_ACTIVE) ? 'A' : '-',
					(turnouts[i].flags & TURNOUT_F_INVERSE) ? 'I' : '-',
					value);
			if (turnouts[i].flags & TURNOUT_F_ISRELAIS) {
				debug ("is relais.... %d", value);
				server->interfaces.SetTurnout(&turnouts[i], value, value);
			}
			else {
				if (turnouts[i].flags & TURNOUT_F_INVERSE)
					server->interfaces.SetTurnout(&turnouts[i], !value, 1);	// motor on
				else
					server->interfaces.SetTurnout(&turnouts[i], value, 1);	// motor on
			}

			jp.Clear();
			jp.AddObject("turnout", _GetJSON(i));
			if (network) network->ChangeListPushToAll(jp.ToString());

			gettimeofday (&turnouts[i].activatetime, NULL);
			changed = 1;

			break;
		}
	}
	UnLock();
	debug ("Exit Turnout:%s Value:%d", name.c_str(), value);

	return 1;
};


// return -1 not found, 0 inactive 1 active
int Turnouts::Get(string name) {
	int i;
	int res = -1;

	//
	Lock();
	for (i = 0; i < max; i++) if (turnouts[i].name[0] != 0) {
		if (name.compare(turnouts[i].name) == 0) {
			if (turnouts[i].flags & TURNOUT_F_TURNOUT) res = 1;
			else res = 0;
			break;
		}
	}
	UnLock();

	return res;
}

//
// got some data from bus
void Turnouts::SetFromBus(string ifname, int addr, int value) {
	int i;
	JSONParse jp;

	debug ("Interface:%s, addr: %d, value:%d", ifname.c_str(), addr, value);

	for (i = 0; i < max; i++) if (turnouts[i].name[0] != 0) {
		if (ifname.compare(turnouts[i].ifname) == 0 && turnouts[i].addr == addr) {
			debug ("Name:%s Flags:%d[%c%c%c%c]", turnouts[i].name, turnouts[i].flags,
					(turnouts[i].flags & TURNOUT_F_ISRELAIS) ? 'R' : '-',
					(turnouts[i].flags & TURNOUT_F_TURNOUT) ? 'T' : '-',
					(turnouts[i].flags & TURNOUT_F_ACTIVE) ? 'A' : '-',
					(turnouts[i].flags & TURNOUT_F_INVERSE) ? 'I' : '-');

//			if (value)	turnouts[i].flags |= TURNOUT_F_ACTIVE;
//			else 		turnouts[i].flags &= ~TURNOUT_F_ACTIVE;

			if (turnouts[i].flags & TURNOUT_F_INVERSE) {
				if (value)	turnouts[i].flags &= ~TURNOUT_F_TURNOUT;
				else 		turnouts[i].flags |= TURNOUT_F_TURNOUT;
			}
			else {
				if (value)	turnouts[i].flags |= TURNOUT_F_TURNOUT;
				else 		turnouts[i].flags &= ~TURNOUT_F_TURNOUT;
			}
			debug ("Name:%s Flags:%d[%c%c%c%c]", turnouts[i].name, turnouts[i].flags,
					(turnouts[i].flags & TURNOUT_F_ISRELAIS) ? 'R' : '-',
					(turnouts[i].flags & TURNOUT_F_TURNOUT) ? 'T' : '-',
					(turnouts[i].flags & TURNOUT_F_ACTIVE) ? 'A' : '-',
					(turnouts[i].flags & TURNOUT_F_INVERSE) ? 'I' : '-');

			jp.AddObject("turnout", _GetJSON(i));
			if(network) network->ChangeListPushToAll(jp.ToString());
		}
	}
};



/*
 * this loop is important: some outputs especially motors needs to be deactivated
 * after a short period of time.
 */
void Turnouts::Loop() {
	int i;
	JSONParse jp;
	struct timeval curtime;

	gettimeofday(&curtime, NULL);

	Lock();

	for (i = 0; i < max; i++) if (turnouts[i].name[0] != 0) {
		if ((turnouts[i].flags & TURNOUT_F_ACTIVE) && ((turnouts[i].flags & TURNOUT_F_ISRELAIS) == 0)) {
			//
			// motor/output still active check timeout and deactivate
			int timediff = (1000 * (curtime.tv_sec - turnouts[i].activatetime.tv_sec)) +
					((curtime.tv_usec - turnouts[i].activatetime.tv_usec) / 1000);
			if (timediff < 0) gettimeofday (&turnouts[i].activatetime, NULL);

			if (timediff > turnouts[i].activetimeout) {
				int turnout = (turnouts[i].flags & TURNOUT_F_TURNOUT) != 0 ? 1 : 0;

				debug ("Name:%s Flags:%d[%c%c%c%c]  Turnout:%d", turnouts[i].name, turnouts[i].flags,
						(turnouts[i].flags & TURNOUT_F_ISRELAIS) ? 'R' : '-',
						(turnouts[i].flags & TURNOUT_F_TURNOUT) ? 'T' : '-',
						(turnouts[i].flags & TURNOUT_F_ACTIVE) ? 'A' : '-',
						(turnouts[i].flags & TURNOUT_F_INVERSE) ? 'I' : '-',
						turnout);

				if (turnouts[i].flags & TURNOUT_F_INVERSE)
					server->interfaces.SetTurnout(&turnouts[i], !turnout, 0);	// motor on
				else
					server->interfaces.SetTurnout(&turnouts[i], turnout, 0);	// motor on

				turnouts[i].flags &= ~TURNOUT_F_ACTIVE;

				jp.Clear();
				jp.AddObject("turnout", _GetJSON(i));
				if (network) network->ChangeListPushToAll(jp.ToString());
			}
		}
	}
	UnLock();
};


string Turnouts::GetName(int idx) {
	string result = "";

	Lock();
	if (idx <= max && idx >= 0)
		result = turnouts[idx].name;
	UnLock();

	return result;
};


int Turnouts::GetFlags(int idx) {
	int result = 0;

	Lock();
	if (idx <= max && idx >= 0)
		result = turnouts[idx].flags;
	UnLock();

	return result;
};



int Turnouts::GetFlags(string name) {
	int i, res = -1;

	//
	Lock();
	for (i = 0; i < max; i++) if (turnouts[i].name[0] != 0) {
		if (name.compare(turnouts[i].name) == 0) {
			res = turnouts[i].flags;
			break;
		}
	}
	UnLock();

	return res;
};


void Turnouts::SetFlags(string name, int flags) {
	int i;

	//
	Lock();
	for (i = 0; i < max; i++) if (turnouts[i].name[0] != 0) {
		if (name.compare(turnouts[i].name) == 0) {
			turnouts[i].flags = flags;
			break;
		}
	}
	UnLock();
};


void Turnouts::SetFlags(int idx, int flags) {
	JSONParse jp;

	Lock();
	if (idx <= max && idx >= 0) {
		turnouts[idx].flags = flags;
		jp.Clear();
		jp.AddObject("turnout", _GetJSON(idx));
		if (network) network->ChangeListPushToAll(jp.ToString());
	}
	UnLock();
};


int Turnouts::GetIdx(string name) {
	int i;
	int res = -1;

	//
	Lock();
	for (i = 0; i < max; i++) if (turnouts[i].name[0] != 0) {
		if (name.compare(turnouts[i].name) == 0) {
			res = i;
			break;
		}
	}
	UnLock();

	return res;
}

