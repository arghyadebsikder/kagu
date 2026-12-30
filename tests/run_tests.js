const fs = require('fs');
const path = require('path');
const vm = require('vm');
const child_process = require('child_process');

if (!global.gc) {
    const res = child_process.spawnSync(process.execPath, ['--expose-gc', ...process.argv.slice(1)], { stdio: 'inherit' });
    process.exit(res.status ?? 0);
}

async function main() {
    // 1. Load the Emscripten module
    // Since it's built with -s ENVIRONMENT=web, it might not export properly in Node.
    // We will evaluate it in a context that mocks a web environment but captures the factory.
    const wasmPath = path.join(__dirname, '../build/bnlang.js');
    if (!fs.existsSync(wasmPath)) {
        console.error(`Error: Could not find ${wasmPath}. Have you built it yet?`);
        process.exit(1);
    }

    const source = fs.readFileSync(wasmPath, 'utf8');
    
    // Create a sandbox to run the web-targeted script
    const sandbox = {
        console: console,
        // Mock enough of the web environment for Emscripten's MODULARIZE=1 wrapper
        self: {},
        window: {},
        performance: { now: () => Date.now() }
    };
    
    vm.runInNewContext(source, sandbox);
    
    // MODULARIZE=1 with EXPORT_NAME=createBNLang puts the factory in the global scope (self/window)
    const createBNLang = sandbox.createBNLang || sandbox.self.createBNLang || sandbox.window.createBNLang;
    if (!createBNLang) {
        console.error("Error: Could not extract createBNLang from the compiled bundle.");
        process.exit(1);
    }

    const mod = await createBNLang();
    const compileFn = mod.cwrap('bnlang_compile', 'number', ['string']);
    const compileWithInputFn = mod.cwrap('bnlang_compile_with_input', 'number', ['string', 'string']);

    function compile(sourceText, inputText) {
        const ptr = (inputText !== undefined)
            ? compileWithInputFn(sourceText, inputText)
            : compileFn(sourceText);
        try {
            const jsonStr = mod.UTF8ToString(ptr);
            return JSON.parse(jsonStr);
        } finally {
            mod._bnlang_free(ptr);
        }
    }

    // 2. Run the tests
    const casesDir = path.join(__dirname, 'cases');
    const errorsDir = path.join(__dirname, 'errors');
    
    let pass = 0;
    let fail = 0;

    function runTestsInDir(dir, expectError) {
        if (!fs.existsSync(dir)) return;
        
        const files = fs.readdirSync(dir).filter(f => f.endsWith('.bnl'));
        for (const file of files) {
            const bnlPath = path.join(dir, file);
            const inPath = path.join(dir, file.replace('.bnl', '.in'));
            const inputText = fs.existsSync(inPath) ? fs.readFileSync(inPath, 'utf8') : undefined;
            const src = fs.readFileSync(bnlPath, 'utf8');
            const res = compile(src, inputText);
            
            const expectedPath = expectError 
                ? path.join(dir, file.replace('.bnl', '.expected.txt'))
                : path.join(dir, file.replace('.bnl', '.expected.c'));
                
            let rawExpectedStr = fs.existsSync(expectedPath) ? fs.readFileSync(expectedPath, 'utf8') : '';
            // Strip BOM if present
            if (rawExpectedStr.charCodeAt(0) === 0xFEFF) {
                rawExpectedStr = rawExpectedStr.slice(1);
            }
            
            let expectedStr = rawExpectedStr.replace(/\r\n/g, '\n').split('\n')
                .filter(line => !line.match(/Read file '.*', length: \d+ bytes/))
                .join('\n').trim();

            let actualStr = '';
            
            // If the baseline expects errors (the expected string contains '--- errors' or '--- bhul')
            if (expectError && expectedStr.includes('--- errors')) {
                if (res.errors && res.errors.length > 0) {
                    actualStr = `--- errors (${res.errors.length}) ---\n`;
                    let errorLines = [];
                    for (const e of res.errors) {
                        errorLines.push(e.message + (e.suggestion ? '\n' + e.suggestion : ''));
                    }
                    // Sort errors in JS to match potential expected sorting differences
                    errorLines.sort();
                    actualStr += errorLines.join('\n');
                    actualStr = actualStr.trim();
                }
                
                // Sort expected errors to match
                let expectedLines = expectedStr.split('\n');
                if (expectedLines.length > 1 && expectedLines[0].startsWith('--- errors')) {
                    let eHeader = expectedLines[0];
                    let eBody = expectedLines.slice(1).join('\n').split(/Line \d+:/).filter(s => s.trim().length > 0).map(s => 'Line ' + s.trim().match(/^\d+/)?.[0] + ':' + s.replace(/^\d+:/, ''));
                    let eErrorLines = [];
                    let curr = '';
                    for (let i = 1; i < expectedLines.length; i++) {
                        if (expectedLines[i].match(/^Line \d+:/) || expectedLines[i].startsWith('Oboidho')) {
                            if (curr) eErrorLines.push(curr);
                            curr = expectedLines[i];
                        } else {
                            if (curr) curr += '\n' + expectedLines[i];
                        }
                    }
                    if (curr) eErrorLines.push(curr);
                    eErrorLines.sort();
                    expectedStr = eHeader + '\n' + eErrorLines.join('\n').trim();
                }
            } else if (expectError && expectedStr.includes('--- bhul')) {
                if (res.errors && res.errors.length > 0) {
                    actualStr = `--- bhul (${res.errors.length}) ---\n`;
                    let errorLines = [];
                    for (const e of res.errors) {
                        const body = e.message.replace(/^Line \d+:\s*/, '');
                        const col = e.col <= 0 ? 1 : e.col;
                        const loc = `Line ${e.line}:${col}`.padEnd(11);
                        let str = `${loc} ${body}`;
                        if (e.suggestion && e.suggestion.length > 0) {
                            str += `\n           ${e.suggestion}`;
                        }
                        errorLines.push(str);
                    }
                    actualStr += errorLines.join('\n');
                    actualStr = actualStr.trim();
                }
            } else {
                actualStr = res.c_code ? res.c_code.replace(/\r\n/g, '\n').trim() : '';
            }

            if (actualStr === expectedStr) {
                pass++;
            } else {
                console.error(`FAIL: ${bnlPath}`);
                console.error(`Expected:\n${expectedStr}`);
                console.error(`Actual:\n${actualStr}`);
                fail++;
            }
        }
    }

    runTestsInDir(casesDir, false);
    runTestsInDir(errorsDir, true);

    console.log(`passed ${pass}, failed ${fail}`);

    if (fail > 0) {
        process.exit(1);
    }

    // 3. Memory loop test
    // Pick the first test case to compile in a loop
    const files = fs.readdirSync(casesDir).filter(f => f.endsWith('.bnl'));
    if (files.length === 0) {
        console.warn("No test cases found for memory loop test.");
        process.exit(0);
    }
    
    const loopSrc = fs.readFileSync(path.join(casesDir, files[0]), 'utf8');
    
    // Warm up JIT and initial allocations
    compile(loopSrc);

    // Force garbage collection before the baseline if possible
    if (global.gc) {
        global.gc();
    }
    const initialMem = process.memoryUsage().heapUsed;
    let maxMem = initialMem;
    
    console.log(`Running memory loop test (500 iterations)...`);
    for (let i = 1; i <= 500; i++) {
        compile(loopSrc);
        
        if (i % 50 === 0) {
            if (global.gc) global.gc();
            const currentMem = process.memoryUsage().heapUsed;
            if (currentMem > maxMem) maxMem = currentMem;
        }
    }
    
    const memGrowth = (maxMem - initialMem) / initialMem;
    console.log(`Memory growth: ${(memGrowth * 100).toFixed(2)}%`);
    
    if (memGrowth > 0.20) {
        console.error(`FAIL: Memory grew by more than 20% (${(memGrowth * 100).toFixed(2)}%)`);
        process.exit(1);
    } else {
        console.log("Memory test passed.");
    }
}

main().catch(err => {
    console.error(err);
    process.exit(1);
});

