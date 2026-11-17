FROM python:3.12-alpine
WORKDIR /app
COPY syslog_receiver.py .
EXPOSE 514/udp
CMD ["python", "syslog_receiver.py"]
