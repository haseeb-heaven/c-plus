/* C+ playground UI: CodeMirror editor, examples, Run/Compile, terminal output. */
(function () {
  'use strict';

  var editor = null;
  var examples = window.CPLUS_EXAMPLES || [];
  var running = false;
  var action = 'run';

  var select = document.getElementById('example-select');
  var newButton = document.getElementById('new-button');
  var saveButton = document.getElementById('save-button');
  var resetButton = document.getElementById('reset-button');
  var runButton = document.getElementById('run-button');
  var runButtonLabel = document.getElementById('run-button-label');
  var runMenuButton = document.getElementById('run-menu-button');
  var runMenu = document.getElementById('run-menu');
  var argsInput = document.getElementById('compiler-args');
  var stdinInput = document.getElementById('stdin-input');
  var output = document.getElementById('output');
  var statusPill = document.getElementById('run-status');
  var previewBanner = document.getElementById('preview-banner');
  var textarea = document.getElementById('code-editor');

  function defineCPlusMode() {
    if (!window.CodeMirror || typeof window.CodeMirror.defineSimpleMode !== 'function') {
      return;
    }
    if (window.CodeMirror.modes && window.CodeMirror.modes.cplus) {
      return;
    }

    window.CodeMirror.defineSimpleMode('cplus', {
      start: [
        { regex: /\/\*/, token: 'comment', next: 'blockComment' },
        { regex: /\/\/.*/, token: 'comment' },
        { regex: /#\s*[A-Za-z_]\w*/, token: 'meta' },
        { regex: /"(?:[^\\"]|\\.)*"/, token: 'string' },
        { regex: /'(?:[^\\']|\\.)*'/, token: 'string' },
        { regex: /\b(?:0[xX][0-9a-fA-F]+|0[bB][01]+|\d+(?:\.\d+)?(?:[eE][+-]?\d+)?)[uUlLfF]*\b/, token: 'number' },
        { regex: /\b(?:if|else|for|while|do|switch|case|default|break|continue|return|goto|try|catch|throw|class|struct|enum|union|typedef|const|static|extern|inline|volatile|register|auto|signed|unsigned|sizeof|void|public|private|protected|namespace|template|using|new|delete|owned|as|true|false|nullptr|NULL)\b/, token: 'keyword' },
        { regex: /\b(?:int|char|short|long|float|double|bool|size_t|ssize_t|ptrdiff_t|int8_t|int16_t|int32_t|int64_t|uint8_t|uint16_t|uint32_t|uint64_t|uintptr_t|Exception|array|vector|string|map|set|unordered_map|unordered_set|stack|arena|data_stack)\b/, token: 'type' },
        { regex: /\b(?:println|print|printf|fprintf|snprintf|malloc_s|calloc_s|realloc_s|free_s|memcpy_s|strcpy_s|main)\b/, token: 'builtin' },
        { regex: /\b[A-Za-z_]\w*(?=\s*\()/, token: 'def' },
        { regex: /[A-Za-z_]\w*/, token: 'variable' },
        { regex: /[{}()\[\]]/, token: 'bracket' },
        { regex: /[+\-*\/%=<>!&|^~?:;,.]+/, token: 'operator' }
      ],
      blockComment: [
        { regex: /.*?\*\//, token: 'comment', next: 'start' },
        { regex: /.*/, token: 'comment' }
      ],
      meta: {
        dontIndentStates: ['blockComment'],
        lineComment: '//'
      }
    });
  }

  function setStatus(text, state) {
    if (!statusPill) {
      return;
    }
    statusPill.textContent = text;
    statusPill.setAttribute('data-state', state);
  }

  function clearOutput() {
    output.textContent = '';
  }

  function appendLine(text, className) {
    var line = document.createElement('span');
    line.className = 'terminal-line ' + (className || 'output');
    line.textContent = text;
    output.appendChild(line);
  }

  function appendBlock(text, className) {
    String(text || '').split(/\r?\n/).forEach(function (line) {
      appendLine(line, className);
    });
  }

  function printWelcome() {
    clearOutput();
    appendLine('C+ playground', 'prompt');
    appendLine('Edit C+ source, choose Compile or Run, then press the button (Ctrl+Enter or F9).', 'muted');
    if (window.CPLUS_WASM_CONFIG && window.CPLUS_WASM_CONFIG.enabled !== true) {
      appendLine('Compiler mode: preview (WASM compiler not bundled).', 'warn');
    } else {
      appendLine('Compiler mode: WASM.', 'muted');
    }
    output.scrollTop = 0;
  }

  function currentExample() {
    var id = select && select.value;
    for (var i = 0; i < examples.length; i++) {
      if (examples[i].id === id) {
        return examples[i];
      }
    }
    return examples[0] || null;
  }

  function loadExample(id) {
    var example = examples[0];
    for (var i = 0; i < examples.length; i++) {
      if (examples[i].id === id) {
        example = examples[i];
        break;
      }
    }
    if (!example) {
      return;
    }

    if (select) {
      select.value = example.id;
    }
    if (stdinInput) {
      stdinInput.value = typeof example.stdin === 'string' ? example.stdin : '';
    }
    if (editor) {
      editor.setValue(example.code);
      editor.clearHistory();
    } else if (textarea) {
      textarea.value = example.code;
    }
    printWelcome();
    appendLine('', 'output');
    appendLine('/* Loaded example: ' + example.name + ' */', 'muted');
    setStatus('Ready', 'ready');
  }

  function setRunning(isRunning) {
    running = isRunning;
    if (runButton) {
      runButton.disabled = isRunning;
    }
    if (runMenuButton) {
      runMenuButton.disabled = isRunning;
    }
  }

  function getArgs() {
    return argsInput ? argsInput.value.trim() : '';
  }

  function getStdin() {
    if (!stdinInput) return '';
    var v = stdinInput.value;
    if (v === '') return '';
    return v.replace(/\\n/g, '\n') + (v.endsWith('\\n') ? '' : '\n');
  }

  function commandLine() {
    var args = getArgs();
    var base = 'c+ main.cp -o main';
    if (args) {
      base = 'c+ ' + args + ' main.cp -o main';
    }
    return action === 'compile' ? base : base + ' && ./main';
  }

  function setAction(nextAction) {
    action = nextAction === 'compile' ? 'compile' : 'run';
    if (runButtonLabel) {
      runButtonLabel.textContent = action === 'compile' ? 'Compile' : 'Run';
    }
    if (runButton) {
      runButton.setAttribute('data-action', action);
      runButton.title = (action === 'compile' ? 'Compile' : 'Run') + ' (Ctrl+Enter or F9)';
    }
    if (runMenu) {
      var items = runMenu.querySelectorAll('[data-action]');
      for (var i = 0; i < items.length; i++) {
        var selected = items[i].getAttribute('data-action') === action;
        items[i].setAttribute('aria-checked', selected ? 'true' : 'false');
      }
    }
  }

  function closeRunMenu() {
    if (runMenu) {
      runMenu.hidden = true;
    }
    if (runMenuButton) {
      runMenuButton.setAttribute('aria-expanded', 'false');
    }
  }

  function openRunMenu() {
    if (runMenu) {
      runMenu.hidden = false;
    }
    if (runMenuButton) {
      runMenuButton.setAttribute('aria-expanded', 'true');
    }
  }

  function runCode() {
    if (running) {
      return;
    }

    var source = editor ? editor.getValue() : (textarea ? textarea.value : '');
    var args = getArgs();
    var stdin = getStdin();
    var selectedAction = action;

    setRunning(true);
    clearOutput();
    appendLine('$ ' + commandLine(), 'prompt');
    appendLine(selectedAction === 'compile' ? 'Compiling in the browser...' : 'Compiling and running in the browser...', 'muted');
    setStatus(selectedAction === 'compile' ? 'Compiling…' : 'Running…', 'running');

    window.CPlusCompiler.run(source, { action: selectedAction, args: args, stdin: stdin }).then(function (result) {
      if (result.preview) {
        appendBlock(result.stderr, 'warn');
        setStatus('Preview mode', 'preview');
        appendLine('', 'output');
        appendLine('No compiler output — preview mode.', 'muted');
        return;
      }

      if (result.stdout) {
        appendBlock(result.stdout, 'output');
      }
      if (result.stderr) {
        appendBlock(result.stderr, 'error');
      }
      appendLine('', 'output');
      if (selectedAction === 'compile') {
        appendLine(result.success ? 'Compilation succeeded.' : 'Compilation failed (exit code ' + result.exitCode + ').', result.success ? 'success' : 'error');
        setStatus(result.success ? 'Compiled' : 'Failed', result.success ? 'done' : 'error');
      } else {
        appendLine('Process exited with code ' + result.exitCode + '.', result.success ? 'success' : 'error');
        setStatus(result.success ? 'Done' : 'Failed', result.success ? 'done' : 'error');
      }
    }).catch(function (error) {
      appendLine('Playground error: ' + (error && error.message ? error.message : String(error)), 'error');
      setStatus('Error', 'error');
    }).then(function () {
      setRunning(false);
    });
  }

  function initEditor() {
    defineCPlusMode();

    if (window.CodeMirror && textarea) {
      editor = window.CodeMirror.fromTextArea(textarea, {
        mode: 'cplus',
        theme: 'material-darker',
        lineNumbers: true,
        indentUnit: 4,
        tabSize: 4,
        indentWithTabs: false,
        matchBrackets: true,
        autoCloseBrackets: true,
        lineWrapping: true,
        extraKeys: {
          'Ctrl-Enter': runCode,
          'Cmd-Enter': runCode,
          'F9': runCode,
          'Tab': function (cm) {
            if (cm.somethingSelected()) {
              cm.indentSelection('add');
            } else {
              cm.replaceSelection('    ', 'end');
            }
          }
        }
      });
    }
  }

  function initExamples() {
    if (!select) {
      return;
    }
    examples.forEach(function (example) {
      var option = document.createElement('option');
      option.value = example.id;
      option.textContent = example.name;
      select.appendChild(option);
    });

    var initial = examples.length ? examples[0].id : '';
    var requested = '';
    try {
      requested = new URLSearchParams(window.location.search).get('example') || '';
    } catch (error) {
      requested = '';
    }
    var matchesRequest = examples.some(function (example) {
      return example.id === requested;
    });
    if (matchesRequest) {
      initial = requested;
    }
    if (initial) {
      loadExample(initial);
    }
  }

  function init() {
    if (previewBanner && window.CPLUS_WASM_CONFIG && window.CPLUS_WASM_CONFIG.enabled === true) {
      previewBanner.hidden = true;
    }

    initEditor();
    initExamples();
    setAction('run');
    closeRunMenu();

    if (select) {
      select.addEventListener('change', function () {
        loadExample(select.value);
        if (editor) {
          editor.focus();
        }
      });
    }

    if (resetButton) {
      resetButton.addEventListener('click', function () {
        loadExample(select ? select.value : '');
      });
    }

    if (newButton) {
      newButton.addEventListener('click', function () {
        if (editor) {
          editor.setValue('');
          editor.clearHistory();
          editor.focus();
        } else if (textarea) {
          textarea.value = '';
          textarea.focus();
        }
        clearOutput();
        appendLine('C+ playground', 'prompt');
        appendLine('New file created.', 'muted');
        setStatus('Ready', 'ready');
      });
    }

    if (saveButton) {
      saveButton.addEventListener('click', function () {
        var source = editor ? editor.getValue() : (textarea ? textarea.value : '');
        var blob = new Blob([source], { type: 'text/plain;charset=utf-8' });
        var url = URL.createObjectURL(blob);
        var a = document.createElement('a');
        a.href = url;
        a.download = 'main.cp';
        document.body.appendChild(a);
        a.click();
        document.body.removeChild(a);
        URL.revokeObjectURL(url);
        setStatus('Saved', 'ready');
      });
    }

    if (runButton) {
      runButton.addEventListener('click', runCode);
    }

    if (runMenuButton) {
      runMenuButton.addEventListener('click', function (event) {
        event.preventDefault();
        event.stopPropagation();
        if (runMenu && runMenu.hidden) {
          openRunMenu();
        } else {
          closeRunMenu();
        }
      });
    }

    if (runMenu) {
      runMenu.addEventListener('click', function (event) {
        var item = event.target && event.target.closest ? event.target.closest('[data-action]') : null;
        if (!item) {
          return;
        }
        setAction(item.getAttribute('data-action'));
        closeRunMenu();
        runCode();
      });
    }

    document.addEventListener('click', function (event) {
      if (!runMenu || runMenu.hidden) {
        return;
      }
      var split = document.getElementById('run-split');
      if (split && split.contains(event.target)) {
        return;
      }
      closeRunMenu();
    });

    document.addEventListener('keydown', function (event) {
      if (event.key === 'Escape') {
        closeRunMenu();
        return;
      }
      var isRunKey = event.key === 'F9' ||
        (event.key === 'Enter' && (event.ctrlKey || event.metaKey));
      if (!isRunKey) {
        return;
      }

      // CodeMirror handles keys inside the editor via extraKeys.
      var inEditor = event.target && event.target.closest && event.target.closest('.CodeMirror');
      if (inEditor) {
        return;
      }
      event.preventDefault();
      runCode();
    });

    window.CPlusCompiler.getMode().then(function (mode) {
      if (mode === 'preview') {
        setStatus('Preview mode', 'preview');
      } else {
        setStatus('Ready', 'ready');
      }
    });
  }

  init();
})();
