#include <cassert>
#include <cstdio>
#include "../rc_car_shield/DebugState.h"

int main() {
  DebugRequests requests;
  requests.request(DebugRequests::Enable);
  requests.request(DebugRequests::Stop);
  assert(requests.take() == DebugRequests::Stop);
  requests.request(DebugRequests::Stop);
  requests.request(DebugRequests::Enable);
  assert(requests.take() == DebugRequests::Stop);
  requests.request(DebugRequests::Disable);
  requests.request(DebugRequests::Stop);
  requests.request(DebugRequests::Enable);
  assert(requests.take() == DebugRequests::Disable);
  assert(requests.take() == DebugRequests::None);
  requests.lockForMaintenance();
  assert(requests.locked() && !requests.stopped());
  assert(requests.take() == DebugRequests::Disable);
  requests.acknowledgeStopped();
  assert(requests.stopped());
  requests.lockForMaintenance();
  assert(!requests.stopped()); // A second update must receive a fresh ACK.
  std::puts("Debug command priority and OTA acknowledgement: all checks passed");
}
