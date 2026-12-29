<?php

/**
 * Saves taxonomy terms, and retries if there is a temporary database error.
 */
class MysqlRetryOnErrorsTaxonomyTermController extends TaxonomyTermController {
  use MysqlRetryOnErrorsSaveTrait;
}
