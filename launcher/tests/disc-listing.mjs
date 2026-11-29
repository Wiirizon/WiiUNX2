// WiiUNX2 GPL-3.0-or-later. Source-wiring checks for installed and disc titles.
import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'../..');
const read=file=>fs.readFileSync(path.join(root,file),'utf8');

test('installed title enumeration excludes the optical drive',()=>{
  const source=read('launcher/src/game/GameList.cpp');
  assert.match(source,/MCP_DEVICE_TYPE_MLC/);
  assert.match(source,/MCP_DEVICE_TYPE_USB/);
  assert.match(source,/MCP_TitleListByAppAndDeviceType/);
  assert.doesNotMatch(source,/MCP_TitleListByAppType\s*\(/);
});

test('disc titles use a separate icon instead of a name suffix',()=>{
  const source=read('launcher/src/menu/MainWindow.cpp');
  assert.match(source,/discIcon=asset\("nxDisc\.png"\)/);
  assert.match(source,/selectedTile\(\)\.id==discTileId&&discIcon/);
  assert.match(source,/iconSize=30\.f/);
  assert.doesNotMatch(source,/\+" \(Disc\)"/);
  const asset=fs.readFileSync(path.join(root,'launcher/data/images/nxDisc.png'));
  assert.deepEqual([...asset.subarray(0,8)],[137,80,78,71,13,10,26,10]);
  assert.equal(asset.readUInt32BE(16),48);
  assert.equal(asset.readUInt32BE(20),48);
});

test('empty ODD results trigger a one-time fixed-capacity, ID-free AUTO-list diagnostic',()=>{
  const source=read('launcher/src/menu/MainWindow.cpp');
  const diagnostic=source.split('static void logAutoDiscCandidates(int handle) {')[1]?.split('\nstatic nx::DiscSample readDisc')[0];
  assert.ok(diagnostic);
  assert.match(diagnostic,/MCP_DEVICE_TYPE_AUTO/);
  assert.match(diagnostic,/constexpr size_t capacity\s*=\s*8192/);
  assert.match(diagnostic,/bytes\s*=\s*capacity\s*\*\s*sizeof\(MCPTitleListType\)/);
  assert.match(diagnostic,/memalign\(64,\s*bytes\)/);
  assert.match(diagnostic,/MCP_TitleListByDeviceType/);
  assert.match(diagnostic,/MCP_APP_TYPE_GAME_WII/);
  assert.match(diagnostic,/indexedDevice/);
  assert.doesNotMatch(diagnostic,/\.titleId|\.path/);
  assert.match(diagnostic,/count\s*>\s*capacity/);
  assert.match(source,/if\(!autoDiagnosticDone\)\s*\{\s*autoDiagnosticDone=true;\s*logAutoDiscCandidates\(handle\);/);
});

test('disc insertion changes Recent ordering without recording a play',()=>{
  const state=read('launcher/src/menu/DiscState.h');
  const source=read('launcher/src/menu/MainWindow.cpp');
  assert.match(state,/recentlyInsertedDiscBefore/);
  assert.match(source,/recentlyInsertedDiscBefore\(aIsDisc,bIsDisc,discIsInserted\)/);
  assert.doesNotMatch(source,/markPlayed\(info->launchId\)/);
});

test('installed game launch selects presentation without changing other launch paths',()=>{
  const source=read('launcher/src/menu/MainWindow.cpp');
  assert.match(source,/if\(launchPresentation==nx::LaunchPresentation::SystemSplash\)\s*\{\s*SYSLaunchTitle\(id\);\s*\}\s*else\s*\{\s*_SYSLaunchTitleWithStdArgsInNoSplash\(id,nullptr\);/);
  assert.match(source,/RPXLoader_LaunchHomebrew\(tile->path\.c_str\(\)\)/);
  assert.match(source,/_SYSLaunchTitleByPathFromLauncher\(disc\.path,0\)/);
  assert.match(source,/Toggle splash/);
  assert.match(source,/System Splash is system-managed; Direct skips it/);
  const options=source.split('void MainWindow::showGlobalOptions() {')[1]?.split('\nvoid MainWindow::toggleLaunchPresentation()')[0];
  assert.ok(options);
  assert.match(options,/\\nInstalled Wii U titles only\.\\n/);
  const optionText=options.split('"Check updates"')[0];
  assert.ok((optionText.match(/\\n/g)||[]).length<=6);
  const toggle=source.split('void MainWindow::toggleLaunchPresentation() {')[1]?.split('\nvoid MainWindow::drawFooter')[0];
  assert.ok(toggle);
  assert.match(toggle,/showGlobalOptions\(\);/);
  assert.match(source,/showOptions\(\)/);
});
