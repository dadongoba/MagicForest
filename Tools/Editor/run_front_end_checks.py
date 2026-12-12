"""Headless checks against a loopback mock provider; no user credentials or gallery writes."""
import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
import os
from pathlib import Path
import signal
import subprocess
import threading
p = argparse.ArgumentParser()
p.add_argument('--project', type=Path, required=True)
p.add_argument('--ue-cmd', type=Path, required=True)
a = p.parse_args()
root = a.project.resolve().parent
records = []
class Handler(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass
    def do_POST(self):
        data = json.loads(self.rfile.read(int(self.headers['Content-Length'])))
        valid = (self.path == '/v1/chat/completions' and data.get('model') == 'configured-model-in-request' and self.headers.get('Authorization') == 'Bearer test-placeholder-key' and data.get('response_format', {}).get('type') == 'json_object')
        records.append({'configured_model_and_dummy_key_and_json': valid})
        body = json.dumps({'choices': [{'message': {'role': 'assistant', 'content': '{"ok":true}'}}]}).encode()
        self.send_response(200 if valid else 400)
        self.send_header('Content-Type', 'application/json')
        self.end_headers()
        try:
            self.wfile.write(body)
        except (BrokenPipeError, ConnectionResetError):
            pass
server = ThreadingHTTPServer(('127.0.0.1', 0), Handler)
threading.Thread(target=server.serve_forever, daemon=True).start()
env = os.environ.copy()
for key in ('FOREST_DIALOGUE_API_KEY', 'FOREST_DIALOGUE_MODEL', 'FOREST_DIALOGUE_BASE_URL'):
    env.pop(key, None)
env['FOREST_TEST_GATEWAY_URL'] = 'http://127.0.0.1:%d/v1' % server.server_port
reports = [root / 'Saved' / (n + '.json') for n in ('FrontEndNativeChecks', 'FrontEndLayoutChecks')]
for report in reports:
    if report.exists():
        report.rename(report.with_suffix('.previous.json'))
command = [str(a.ue_cmd.resolve()), str(a.project.resolve()), '-run=pythonscript', '-EnablePlugins=PythonScriptPlugin', '-script=' + str(root / 'Tools/Editor/check_front_end.py'), '-unattended', '-nop4', '-nosplash', '-nosound', '-NoLiveCoding', '-stdout', '-FullStdOutLogOutput', '-RenderOffscreen', '-AllowCommandletRendering', '-ini:Engine:[DevOptions.Shaders]:NumUnusedShaderCompilingThreads=9', '-ini:Engine:[DevOptions.Shaders]:PercentageUnusedShaderCompilingThreads=90']
log = root / 'Saved/FrontEndChecks.log'
try:
    with log.open('w') as output:
        child = subprocess.Popen(command, stdout=output, stderr=subprocess.STDOUT, env=env, start_new_session=True)
        try:
            code = child.wait(timeout=1200)
        except BaseException:
            os.killpg(child.pid, signal.SIGTERM)
            child.wait(timeout=20)
            raise
finally:
    server.shutdown()
for report in reports:
    data = json.loads(report.read_text()) if report.exists() else {}
    assert code == 0 and data.get('passed'), str(log) + ' / ' + str(report)
assert records and all(r['configured_model_and_dummy_key_and_json'] for r in records), 'Mock provider contract failed'
(root / 'Saved/FrontEndMockChecks.json').write_text(json.dumps({'passed': True, 'requests': records, 'scope': 'Loopback only; dummy key; no external provider requests'}, indent=2))
print('FRONT_END_NATIVE_HTTP_AND_20_SLATE_FRAMES_PASS')
