const { app, BrowserWindow, ipcMain } = require("electron");
const path = require("path");
const { runAnkaDil } = require("./ankadil_runner");

function createWindow() {
  const win = new BrowserWindow({
    width: 1200,
    height: 800,
    webPreferences: {
      nodeIntegration: true,
      contextIsolation: false
    }
  });

  win.loadFile("index.html");
}

app.whenReady().then(() => {
  createWindow();

  ipcMain.handle("run-ankadil", async (_, code) => {
    return await runAnkaDil(code);
  });
});

app.on("window-all-closed", () => {
  if (process.platform !== "darwin") {
    app.quit();
  }
});