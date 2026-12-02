from http.server import BaseHTTPRequestHandler, HTTPServer


class WebPage(BaseHTTPRequestHandler):
    def do_GET(self):
        content = '我爱嵌入式'.encode('utf-8')
        self.send_response(200)
        self.send_header('Content-Type', 'text/plain; charset=utf-8')
        self.send_header('Content-Length', str(len(content)))
        self.end_headers()
        self.wfile.write(content)


if __name__ == '__main__':
    server = HTTPServer(('127.0.0.1', 18080), WebPage)
    print('网页已启动：http://127.0.0.1:18080', flush=True)
    server.serve_forever()
