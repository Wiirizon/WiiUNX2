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
  assert.match(source,/nxButtonX\.png","Launch: System Splash"/);
  assert.match(source,/optionsPrompts\[2\]\.caption->setText\(\(std::string\("Launch: "\)\+/);
  const options=source.split('void MainWindow::showGlobalOptions() {')[1]?.split('\nvoid MainWindow::toggleLaunchPresentation()')[0];
  assert.ok(options);
  const optionText=options.split('"Check updates"')[0];
  const lines=[...optionText.matchAll(/"([^"]*)"/g)].map(([,line])=>line).join('').split('\\n');
  assert.ok(lines.length>=8&&lines.length<=10);
  assert.match(optionText,/WiiUNX2 "\+std::string\(WIIUNX2_VERSION\)/);
  assert.ok(lines.includes(''));
  assert.ok(lines.includes('CONTROLS'));
  assert.ok(lines.includes('Move: D-pad / left stick'));
  assert.ok(lines.includes('Touch: Select once; tap again to open'));
  assert.doesNotMatch(optionText,/Launch:|System Splash|Installed Wii U titles only|Direct skips/);
  assert.match(options,/message\.setMaxWidth\(950,GuiText::WRAP\)/);
  assert.match(options,/message\.setLinesToDraw\(14\)/);
  assert.match(options,/message\.setFontSize\(20\)/);
  assert.match(source,/void MainWindow::showMessage\(const std::string &text,bool power\) \{\s*message\.setMaxWidth\(840,GuiText::WRAP\);\s*message\.setLinesToDraw\(10\);/);
  const toggle=source.split('void MainWindow::toggleLaunchPresentation() {')[1]?.split('\nvoid MainWindow::drawFooter')[0];
  assert.ok(toggle);
  assert.doesNotMatch(toggle,/showGlobalOptions\(\);/);
  assert.match(toggle,/optionsPrompts\[2\]\.caption->setText/);
  assert.match(toggle,/requestSound\(MenuSound::Click\);/);
  assert.match(source,/showOptions\(\)/);
});

test('keyboard focus uses the same animated gradient as tile and account selection',()=>{
  const source=read('launcher/src/menu/MainWindow.cpp');
  const helper=source.split('void MainWindow::drawSelectionGradient(')[1]?.split('\nvoid MainWindow::drawText')[0];
  assert.ok(helper);
  assert.match(helper,/selectionGradientPhase\(frame\)/);
  assert.match(helper,/const float blend=phase-float\(current\)/);
  assert.match(helper,/focus\.setScaleX\(scaleX\)/);
  assert.match(helper,/focus\.setScaleY\(scaleY\)/);
  assert.match(source,/drawSelectionGradient\(tileFocusFrames,v,x,330,280\.f\/288\.f,280\.f\/288\.f\)/);
  assert.match(source,/drawSelectionGradient\(tileFocusFrames,v,x,360,156\.f\/288\.f,172\.f\/288\.f\)/);
  const keyboard=source.split('void MainWindow::drawSearch(CVideo *v) {')[1]?.split('\nvoid MainWindow::showOptions')[0];
  assert.ok(keyboard);
  assert.match(keyboard,/if\(i==keyboardIndex\) drawSelectionGradient\(keyFocusFrames,v,x,y,1\.f,1\.f\)/);
});
