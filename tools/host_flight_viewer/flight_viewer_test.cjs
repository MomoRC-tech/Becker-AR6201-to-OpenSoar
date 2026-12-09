// Run with: node --test tools/host_flight_viewer/flight_viewer_test.cjs
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const test = require('node:test');
const vm = require('node:vm');

const source = fs.readFileSync(path.join(__dirname, '../../firmware/bridge/flight_page.cpp'), 'utf8');
const script = source.match(/<script>([\s\S]*?)<\/script>/)[1];
const context = vm.createContext({
  document: { getElementById() {} },
  fetch: () => new Promise(() => {})
});
const readLog = vm.runInContext(script + '\nreadLog', context);

function fixture(minutes, events) {
  const csv = (header, rows) => [header, ...rows.map(row => row.join(','))].join('\r\n');
  return readLog([
    csv('start,uptime_s,event,detail', events),
    csv('start,uptime_s,supply_min_v,speed_kmh', minutes)
  ]);
}

test('restart bounds an unfinished flight and retains its saved count', () => {
  const log = fixture([[1, 60, 12, 50], [2, 60, 12, 60]], [
    [1, 15, 'takeoff'], [1, 65, 'no_track', 'count 3'],
    [2, 0, 'start', 'power on'], [2, 20, 'takeoff'],
    [2, 80, 'landing'], [2, 80, 'no_track', 'count 1']
  ]);

  const [unfinished, complete] = log.flights;
  assert.equal(unfinished.b, null);
  assert.deepEqual(Array.from(unfinished.rows, row => row.start), ['1']);
  assert.equal(unfinished.nt, 3);
  assert.equal(complete.nt, 1);
  assert.deepEqual(Array.from(complete.rows, row => row.start), ['2']);
});

test('retained minutes before the first takeoff remain visible with a later flight', () => {
  const log = fixture([[4, 600, 12, ''], [5, 60, 12, 60]], [
    [5, 0, 'start', 'power on'], [5, 20, 'takeoff'], [5, 80, 'landing']
  ]);

  assert.equal(log.showWhole, true);
  assert.equal(log.flights.length, 1);
  assert.deepEqual(Array.from(log.whole.rows, row => row.start), ['4', '5']);
});

test('a same-second next takeoff does not inherit or share the prior count', () => {
  const log = fixture([[3, 60, 12, 55]], [
    [3, 20, 'takeoff'], [3, 60, 'landing'], [3, 60, 'no_track', 'count 2'],
    [3, 60, 'takeoff'], [3, 60, 'warning', 'level 2'],
    [3, 180, 'landing'], [3, 190, 'no_track', 'count 4']
  ]);

  const [first, second] = log.flights;
  assert.equal(first.nt, 2);
  assert.equal(second.nt, null);
  assert.equal(first.ev.some(row => row.event === 'warning'), false);
  assert.equal(second.ev.some(row => row.event === 'warning'), true);
});

test('an event-only log keeps a flight even when power is lost before a minute is saved', () => {
  const log = fixture([], [[1, 12, 'takeoff'], [2, 0, 'start', 'power on']]);

  assert.equal(log.flights.length, 1);
  assert.equal(log.flights[0].b, null);
  assert.equal(log.flights[0].nt, null);
  assert.equal(log.flights[0].rows.length, 0);
});

test('a zero-byte minute file leaves available events readable', () => {
  const log = readLog(['', 'start,uptime_s,event,detail\n1,0,start,power on']);

  assert.equal(log.minutes.length, 0);
  assert.equal(log.events.length, 1);
});
