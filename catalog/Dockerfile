FROM python:3-slim
WORKDIR /app
COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt && useradd --system --create-home catalog && mkdir /packages /staticfiles && chown catalog /packages /staticfiles
COPY . /app/catalog/
USER catalog
ENV DJANGO_SETTINGS_MODULE=catalog.settings CATALOG_PACKAGE_ROOT=/packages CATALOG_STATIC_ROOT=/staticfiles CATALOG_SERVE_STATIC=1 PYTHONDONTWRITEBYTECODE=1
CMD ["sh", "-c", "python -m django migrate && python -m django collectstatic --noinput && exec gunicorn catalog.wsgi:application --bind 0.0.0.0:8000"]
