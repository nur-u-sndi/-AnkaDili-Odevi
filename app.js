const editor = document.getElementById("editor");
const output = document.getElementById("output");
const statusBar = document.getElementById("status");
const fileInput = document.getElementById("fileInput");

function setStatus(text) {
  statusBar.textContent = text;
}

function ornekYukle() {
  editor.value = `metin isim = "Ayse";
yazdir("Merhaba " + isim);

sayi i = 5;
sayi toplam = 0;

iken (i > 0) {
    yazdir(i);
    toplam = toplam + i;
    i = i - 1;
}

yazdir("Toplam = " + toplam);

mantiksal durum = dogru;

eger (durum == dogru) {
    yazdir("Program dogru calisti.");
} degilse {
    yazdir("Program yanlis calisti.");
}`;
  output.textContent = "Örnek kod yüklendi.";
  setStatus("Örnek kod hazır.");
}

function temizle() {
  editor.value = "";
  output.textContent = "";
  setStatus("Temizlendi.");
}

function kaydet() {
  const blob = new Blob([editor.value], { type: "text/plain;charset=utf-8" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = "ornek.anka";
  a.click();
  URL.revokeObjectURL(a.href);
  setStatus("Dosya kaydedildi.");
}

function dosyaAc() {
  fileInput.click();
}

fileInput.addEventListener("change", (e) => {
  const file = e.target.files[0];
  if (!file) return;

  const reader = new FileReader();
  reader.onload = (ev) => {
    editor.value = ev.target.result;
    setStatus("Dosya açıldı.");
  };
  reader.readAsText(file, "utf-8");
});

function ifadeDegeri(expr, env) {
  let js = expr.trim();
  js = js.replace(/\bdogru\b/g, "true");
  js = js.replace(/\byanlis\b/g, "false");

  const names = Object.keys(env);
  const values = Object.values(env);

  try {
    return Function(...names, `return (${js});`)(...values);
  } catch {
    throw new Error("Ifade cozumlenemedi: " + expr);
  }
}

function tipBul(v) {
  if (typeof v === "number") return "sayi";
  if (typeof v === "string") return "metin";
  if (typeof v === "boolean") return "mantiksal";
  throw new Error("Desteklenmeyen veri tipi.");
}

function tipKontrol(expected, actual, name) {
  if (expected !== actual) {
    throw new Error(`'${name}' degiskenine yanlis tip atandi. Beklenen ${expected}, gelen ${actual}.`);
  }
}

function blokBul(lines, startIndex) {
  let block = [];
  let depth = 0;
  let started = false;

  for (let i = startIndex; i < lines.length; i++) {
    const raw = lines[i];
    const openCount = (raw.match(/{/g) || []).length;
    const closeCount = (raw.match(/}/g) || []).length;

    if (openCount > 0) {
      depth += openCount;
      if (!started) {
        started = true;
        continue;
      }
    }

    if (closeCount > 0) {
      depth -= closeCount;
      if (depth <= 0) {
        return { block, endIndex: i };
      }
    }

    if (started) block.push(raw);
  }

  throw new Error("Kapanis suslu parantezi eksik.");
}

function yorumla(source) {
  const lines = source.split("\n");
  const env = {};
  const types = {};
  const out = [];

  function runChunk(chunk) {
    for (let i = 0; i < chunk.length; i++) {
      let line = chunk[i].trim();
      if (!line || line.startsWith("//")) continue;

      let m;

      m = line.match(/^(sayi|metin|mantiksal)\s+([A-Za-z_][A-Za-z0-9_]*)\s*=\s*(.+);$/);
      if (m) {
        const type = m[1];
        const name = m[2];
        const expr = m[3];
        const value = ifadeDegeri(expr, env);
        tipKontrol(type, tipBul(value), name);
        env[name] = value;
        types[name] = type;
        continue;
      }

      m = line.match(/^([A-Za-z_][A-Za-z0-9_]*)\s*=\s*(.+);$/);
      if (m) {
        const name = m[1];
        const expr = m[2];

        if (!(name in env)) {
          throw new Error(`'${name}' degiskeni tanimli degil.`);
        }

        const value = ifadeDegeri(expr, env);
        tipKontrol(types[name], tipBul(value), name);
        env[name] = value;
        continue;
      }

      m = line.match(/^yazdir\s*\((.*)\)\s*;$/);
      if (m) {
        const value = ifadeDegeri(m[1], env);
        out.push(String(value));
        continue;
      }

      m = line.match(/^eger\s*\((.*)\)\s*\{$/);
      if (m) {
        const condition = ifadeDegeri(m[1], env);
        if (typeof condition !== "boolean") {
          throw new Error("Kosul mantiksal olmalidir.");
        }

        const thenData = blokBul(chunk, i);
        let jump = thenData.endIndex;
        let elseData = null;

        if (jump + 1 < chunk.length) {
          const nextLine = chunk[jump + 1].trim();
          if (/^degilse\s*\{$/.test(nextLine)) {
            elseData = blokBul(chunk, jump + 1);
            jump = elseData.endIndex;
          }
        }

        if (condition) {
          runChunk(thenData.block);
        } else if (elseData) {
          runChunk(elseData.block);
        }

        i = jump;
        continue;
      }

      m = line.match(/^iken\s*\((.*)\)\s*\{$/);
      if (m) {
        const conditionExpr = m[1];
        const whileData = blokBul(chunk, i);

        let safety = 0;
        while (true) {
          const condition = ifadeDegeri(conditionExpr, env);
          if (typeof condition !== "boolean") {
            throw new Error("Kosul mantiksal olmalidir.");
          }
          if (!condition) break;

          runChunk(whileData.block);

          safety++;
          if (safety > 10000) {
            throw new Error("Cok fazla dongu calisti. Sonsuz dongu olabilir.");
          }
        }

        i = whileData.endIndex;
        continue;
      }

      if (line === "{" || line === "}") continue;

      throw new Error("Anlasilmayan satir: " + line);
    }
  }

  runChunk(lines);
  return out;
}

async function calistir() {
  try {
    const { ipcRenderer } = window.require("electron");

    const result = await ipcRenderer.invoke("run-ankadil", editor.value);

    output.textContent = result.output || "";
    setStatus(result.ok ? "C++ motoru ile calistirildi." : "C++ tarafinda hata olustu.");
  } catch (err) {
    output.textContent = "HATA: " + err.message;
    setStatus("Baglanti hatasi.");
  }
}


document.getElementById("sampleBtn").addEventListener("click", ornekYukle);
document.getElementById("runBtn").addEventListener("click", calistir);
document.getElementById("clearBtn").addEventListener("click", temizle);
document.getElementById("saveBtn").addEventListener("click", kaydet);
document.getElementById("openBtn").addEventListener("click", dosyaAc);

ornekYukle();