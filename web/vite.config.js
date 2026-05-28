import { defineConfig } from "vite";
import react from "@vitejs/plugin-react";
import { minify } from "terser";
import fs from "fs";
import path from "path";

const isPages = process.env.GITHUB_PAGES === "1";

// Plugin to minify worker output
const minifyWorkerPlugin = {
  name: "minify-worker",
  apply: "build",
  async writeBundle(options) {
    const outDir = options.dir || "dist";
    const jsDir = path.join(outDir, "js");
    
    if (fs.existsSync(jsDir)) {
      const files = fs.readdirSync(jsDir);
      for (const file of files) {
        if (file.endsWith(".js")) {
          const filePath = path.join(jsDir, file);
          const code = fs.readFileSync(filePath, "utf-8");
          // Check if this is a worker file (contains self.onmessage)
          if (code.includes("self.onmessage")) {
            const result = await minify(code, {
              compress: { drop_console: false, drop_debugger: true },
              format: { comments: false },
            });
            fs.writeFileSync(filePath, result.code);
          }
        }
      }
    }
  },
};

export default defineConfig({
  plugins: [react(), minifyWorkerPlugin],
  base: isPages ? "/tablut.cpp/" : "/",
  server: {
    /*
     * COOP/COEP headers needed to load the AI worker's WASM module in a cross-origin isolated context.
     * these headers are needed to be set in the server
     * if not possible, there is the workaround coi-serviceworker.js that can be registered in the main thread to set the headers for WASM requests.
     * github: https://github.com/gzuidhof/coi-serviceworker
    /*
    /*headers: {
      "Cross-Origin-Opener-Policy": "same-origin",
      "Cross-Origin-Embedder-Policy": "require-corp",
    },*/
  },
  preview: {
    /*headers: {
      "Cross-Origin-Opener-Policy": "same-origin",
      "Cross-Origin-Embedder-Policy": "require-corp",
    },*/
  },
  build: {
    minify: "terser",
    terserOptions: {
      compress: {
        drop_console: false,
        drop_debugger: true,
      },
      format: {
        comments: false,
      },
    },
    rollupOptions: {
      output: {
        manualChunks(id) {
          if (id.includes("node_modules/react") || id.includes("node_modules/react-dom")) {
            return "react";
          }
        },
        chunkFileNames: "js/[hash].js",
        entryFileNames: "js/[hash].js",
        assetFileNames: "[ext]/[hash].[ext]",
      },
    },
    cssCodeSplit: true,
    sourcemap: false,
  },
  worker: {
    rollupOptions: {
      output: {
        chunkFileNames: "js/[hash].js",
        entryFileNames: "js/[hash].js",
        assetFileNames: "js/[hash][extname]",
      },
    },
  },
});
